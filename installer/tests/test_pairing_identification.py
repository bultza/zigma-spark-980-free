"""Pre-pairing identification tolerates vendor differences and hides other fields."""
import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock
import urllib.error

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'computer'))
import wizard
import ssh_output


class PairingIdentification(unittest.TestCase):
    def query(self, body=b'', error=None):
        output = io.StringIO()
        response = mock.MagicMock()
        response.__enter__.return_value.read.return_value = body
        opener = mock.Mock()
        opener.open.return_value = response
        opener.open.side_effect = error
        with mock.patch.object(wizard.urllib.request, 'build_opener', return_value=opener) as build, \
                contextlib.redirect_stdout(output):
            self.identification = wizard.log_pairing_firmware()
        self.assertEqual(build.call_args.args[0].proxies, {})
        opener.open.assert_called_once_with('http://192.168.99.1/', timeout=3)
        if error is None:
            response.__enter__.return_value.read.assert_called_once_with(4097)
        return output.getvalue()

    def test_weback_identification_only_logs_allowlisted_fields(self):
        output = self.query(json.dumps({'firmware_version': '1.6.7',
            'firmware_type': 'yubot-ywls', 'Cloud_Token': 'PRIVATE-TOKEN'}).encode())
        self.assertIn('firmware_version="1.6.7"', output)
        self.assertIn('firmware_type="yubot-ywls"', output)
        self.assertNotIn('PRIVATE-TOKEN', output)
        self.assertNotIn('Cloud_Token', output)

    def test_ciccio_not_json_response_still_identifies_version(self):
        output = self.query(b'{"error":"not json","firmware_version":"2.2.0"}')
        self.assertIn('firmware_version="2.2.0"', output)
        self.assertIn('firmware_type=unavailable', output)

    def test_failed_or_unsupported_queries_do_not_abort(self):
        for body in (b'not json', b'[]', b'\xff', b'x' * 4097):
            with self.subTest(body=body[:20]):
                output = self.query(body)
                self.assertIn('continuing pairing', output)
                self.assertNotIn('WARNING', output)
        for error in (TimeoutError('PRIVATE'), urllib.error.URLError('PRIVATE'),
                      urllib.error.HTTPError('http://192.168.99.1/', 404, 'PRIVATE', {}, None)):
            output = self.query(error=error)
            self.assertIn('continuing pairing', output)
            self.assertNotIn('PRIVATE', output)
            self.assertNotIn('WARNING', output)
            if isinstance(error, urllib.error.HTTPError):
                error.close()

    def test_reported_variants_are_visible(self):
        for version in ('2.2.0', '2.2.1', '1.6.7', '1.6.0', '9.9.9'):
            with self.subTest(version=version):
                output = self.query(json.dumps({'firmware_version': version}).encode())
                self.assertIn('[YGCLIENT] Reported variant: "' + version + '"', output)
                self.assertIn('not an exact binary identification', output)
                self.assertNotIn('WARNING', output)

    def test_missing_both_fields_warns_without_confirming_variant(self):
        for body in (b'{"error":"not json"}', b'{}',
                     b'{"firmware_version":null,"firmware_type":null}'):
            with self.subTest(body=body):
                output = self.query(body)
                self.assertEqual(self.identification, {
                    'status': 'unavailable', 'firmware_version': None, 'firmware_type': None})
                self.assertIn('WARNING: UART INSTALLATION MAY BE NEEDED', output)
                self.assertIn('possible 1.7.1 family (unconfirmed)', output)
                self.assertIn(wizard.UART_INSTALL_GUIDE, output)
                self.assertIn('Pairing will continue', output)

    def test_type_only_does_not_trigger_uart_warning(self):
        output = self.query(b'{"firmware_type":"yubot-ywls"}')
        self.assertIn('[YGCLIENT] Reported type: "yubot-ywls"; version unknown.', output)
        self.assertNotIn('WARNING', output)

    def test_invalid_fields_and_control_characters(self):
        output = self.query(json.dumps({'firmware_version': {'secret': 'PRIVATE'},
                                       'firmware_type': 'x' * 129}).encode())
        self.assertEqual(output.count('=unavailable'), 2)
        self.assertNotIn('PRIVATE', output)
        output = self.query(b'{"firmware_version":"1.0\\nFORGED\\u001b"}')
        self.assertIn(r'1.0\nFORGED\u001b', output)
        self.assertNotIn('\nFORGED', output)

    def test_identification_survives_download_timeout_diagnostic(self):
        self.query(b'{"firmware_version":"1.6.7","firmware_type":"yubot-ywls","token":"PRIVATE"}')
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stderr(io.StringIO()):
            path = ssh_output.report_exception(TimeoutError('No robot script download'), tmp,
                                               robot_firmware=self.identification)
            record = json.loads(path.read_text())
            self.assertEqual(record['robot_firmware'], {
                'firmware_version': '1.6.7', 'firmware_type': 'yubot-ywls', 'status': 'identified'})
            self.assertEqual(record['type'], 'TimeoutError')
            self.assertNotIn('PRIVATE', path.read_text())
            self.assertEqual(path.stat().st_mode & 0o777, 0o600)

    def test_missing_type_and_failed_query_are_serializable(self):
        for body, error, expected in (
                (b'{"error":"not json","firmware_version":"2.2.0"}', None, 'identified'),
                (b'', TimeoutError(), 'query_failed')):
            self.query(body, error)
            with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stderr(io.StringIO()):
                path = ssh_output.report_exception(TimeoutError(), tmp, robot_firmware=self.identification)
                info = json.loads(path.read_text())['robot_firmware']
                self.assertIsNone(info['firmware_type'])
                self.assertEqual(info['status'], expected)

    def test_ssh_report_allowlists_firmware_fields(self):
        with tempfile.TemporaryDirectory() as tmp:
            path, record = ssh_output.report(Path(tmp), 'check', b'', b'', 1, False, [0, 0],
                robot_firmware={'firmware_version': '2.2.1', 'status': 'identified',
                                'firmware_type': None, 'Cloud_Token': 'PRIVATE'})
            self.assertEqual(record['robot_firmware']['firmware_version'], '2.2.1')
            self.assertNotIn('PRIVATE', path.read_text())

    def test_completion_timeout_report_excludes_remote_contents(self):
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stderr(io.StringIO()):
            path = ssh_output.report_exception(TimeoutError('Installation completion not verified'), tmp,
                completion={'last_probe': {'status': 'ssh_check_failed', 'error_type': 'RuntimeError',
                                           'stderr': 'password=PRIVATE'},
                            'remote_snapshot': {'status': 'read', 'pending': False, 'result_files': 2,
                                                'matching_ssh_results': 1, 'matching_completed_profile': True,
                                                'raw': 'secret=PRIVATE'}})
            record = json.loads(path.read_text())
            self.assertEqual(record['completion']['remote_snapshot']['matching_ssh_results'], 1)
            self.assertNotIn('PRIVATE', path.read_text())


if __name__ == '__main__':
    unittest.main()
