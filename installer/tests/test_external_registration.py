"""Exercise the registration choice without Wi-Fi changes or robot access."""
import ast
import contextlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest import mock
import urllib.request

SOURCE = Path(__file__).resolve().parents[1]/'computer/wizard.py'
tree = ast.parse(SOURCE.read_text())
ns = {'json': json, 'urllib': __import__('urllib'), 'trace': lambda text: None}
exec(compile(ast.Module(body=[n for n in tree.body if isinstance(n, ast.FunctionDef)
                             and n.name == 'choose_registration'], type_ignores=[]), str(SOURCE), 'exec'), ns)


class ExternalRegistration(unittest.TestCase):
    def run_choice(self, directory, answers):
        with mock.patch('builtins.input', side_effect=answers), contextlib.redirect_stdout(io.StringIO()):
            return ns['choose_registration'](directory)

    def test_default_and_no_never_contact_server(self):
        with tempfile.TemporaryDirectory() as temp, mock.patch('urllib.request.urlopen') as request:
            for answer in ('', 'n', 'No'):
                self.assertEqual(self.run_choice(Path(temp), [answer]), 'http://127.0.0.1/')
            request.assert_not_called()
            self.assertEqual(list(Path(temp).iterdir()), [])

    def test_optin_uses_plain_php_paths(self):
        response = mock.MagicMock()
        response.__enter__.return_value = response
        response.geturl.return_value = 'https://www.bultza.com/free-sigma/health.php'
        response.read.return_value = b'{"service":"zigma-external-register","protocol":1}'
        with tempfile.TemporaryDirectory() as temp, mock.patch('urllib.request.urlopen', return_value=response):
            directory = Path(temp)
            first = self.run_choice(directory, ['invalid', 'yes'])
            second = self.run_choice(directory, ['y'])
            self.assertEqual(first, second)
            self.assertEqual(second, 'https://www.bultza.com/free-sigma/installer.php')
            self.assertEqual(json.loads((directory/'external-registration.json').read_text())['registration_url'], second)

    def test_redirect_or_wrong_service_fails_before_pairing(self):
        response = mock.MagicMock(); response.__enter__.return_value = response
        with tempfile.TemporaryDirectory() as temp, mock.patch('urllib.request.urlopen', return_value=response):
            response.geturl.return_value = 'https://other.invalid/'
            with self.assertRaises(ValueError):
                self.run_choice(Path(temp), ['yes'])
            response.geturl.return_value = 'https://www.bultza.com/free-sigma/health.php'
            response.read.return_value = b'{}'
            with self.assertRaises(ValueError):
                self.run_choice(Path(temp), ['yes'])
            self.assertFalse((Path(temp)/'external-registration.json').exists())

    def test_pairing_uses_selected_url_and_local_script(self):
        calls = [n for n in ast.walk(tree) if isinstance(n, ast.Call) and
                 isinstance(n.func, ast.Attribute) and n.func.attr == 'build_config']
        self.assertEqual(len(calls), 1)
        self.assertEqual(ast.unparse(calls[0].args[4]), 'register_url')
        self.assertEqual(ast.unparse(calls[0].args[5]), "base + '/install.sh'")
