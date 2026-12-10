"""Failed/late SSH handshakes remain diagnostic without terminal tracebacks."""
import ast
import io
import logging
from pathlib import Path
import tempfile
import time
import unittest
from unittest.mock import MagicMock, patch
import paramiko

source=Path(__file__).resolve().parents[1]/'computer/wizard.py'
node=next(n for n in ast.parse(source.read_text()).body if isinstance(n,ast.ClassDef) and n.name=='Robot')
namespace={'time':time,'trace':lambda *_:None}
exec(compile(ast.Module(body=[node],type_ignores=[]),str(source),'exec'),namespace)
Robot=namespace['Robot']

class SSHTransportLogging(unittest.TestCase):
    def test_failure_propagates_once_and_late_log_stays_in_session_file(self):
        with tempfile.TemporaryDirectory() as directory:
            robot=Robot('192.0.2.1',None,Path(directory))
            terminal=io.StringIO();handler=logging.StreamHandler(terminal)
            root=logging.getLogger();root.addHandler(handler)
            client=MagicMock();client.__enter__.return_value=client
            client.connect.side_effect=paramiko.SSHException('No existing session')
            try:
                with patch.object(paramiko,'SSHClient',return_value=client):
                    with self.assertRaisesRegex(paramiko.SSHException,'No existing session'):
                        robot.command('read-only-fixture')
                client.connect.assert_called_once();client.exec_command.assert_not_called()
                client.__exit__.assert_called_once()
                options=client.connect.call_args.kwargs
                self.assertGreater(options['timeout'],options['banner_timeout'])
                self.assertEqual(options['auth_timeout'],8)
                self.assertEqual(options['banner_timeout'],30)
                self.assertFalse((Path(directory)/'known_hosts').exists())
                self.assertFalse((Path(directory)/'connection.txt').exists())
                logger=logging.getLogger(client.set_log_channel.call_args.args[0])
                logger.error('Late banner failure: Bad file descriptor')
                self.assertEqual(terminal.getvalue(),'')
                self.assertIn('Late banner failure', (Path(directory)/'ssh-transport.log').read_text())
                self.assertIs(robot.ssh_logger(),logger);self.assertEqual(len(logger.handlers),1)
                # Authentication failures must still reach the caller, not be retried here.
                client.connect.side_effect=paramiko.AuthenticationException('bad key')
                with patch.object(paramiko,'SSHClient',return_value=client):
                    with self.assertRaises(paramiko.AuthenticationException):robot.command('read-only-fixture')
            finally:
                root.removeHandler(handler)
                for h in robot.ssh_logger().handlers[:]:h.close();robot.ssh_logger().removeHandler(h)

    def test_authenticated_session_survives_failed_completion_probe(self):
        with tempfile.TemporaryDirectory() as directory:
            directory = Path(directory)
            (directory/'zigma_key').write_text('fixture only')
            robot = Robot('192.0.2.1', None, directory)
            robot.host_key = paramiko.RSAKey.generate(1024)
            client = MagicMock(); client.__enter__.return_value = client
            client.exec_command.side_effect = TimeoutError('completion probe failed')
            try:
                with patch.object(paramiko, 'SSHClient', return_value=client):
                    with self.assertRaises(TimeoutError): robot.command('completion-probe')
                self.assertEqual(paramiko.HostKeys(str(directory/'known_hosts'))['192.0.2.1']['ssh-rsa'], robot.host_key)
                self.assertIn('SSH: root@192.0.2.1', (directory/'connection.txt').read_text())
                saved = 'Web: http://192.0.2.1:8765\nSSH: root@192.0.2.1\n'
                (directory/'connection.txt').write_text(saved)
                with patch.object(paramiko, 'SSHClient', return_value=client):
                    with self.assertRaises(TimeoutError): robot.command('completion-probe')
                self.assertEqual((directory/'connection.txt').read_text(), saved)
            finally:
                for handler in robot.ssh_logger().handlers[:]:
                    handler.close(); robot.ssh_logger().removeHandler(handler)

    def test_all_installer_handshakes_allow_slow_banner(self):
        for name in ('wizard.py', 'nor_backup.py', 'upgrade.py'):
            tree = ast.parse((source.parent/name).read_text())
            calls = [node for node in ast.walk(tree) if isinstance(node, ast.Call)
                     and isinstance(node.func, ast.Attribute) and node.func.attr == 'connect'
                     and any(k.arg == 'banner_timeout' for k in node.keywords)]
            self.assertTrue(calls, name)
            for call in calls:
                options = {k.arg: ast.literal_eval(k.value) for k in call.keywords
                           if k.arg in ('timeout', 'banner_timeout', 'auth_timeout')}
                with self.subTest(file=name):
                    self.assertEqual(options['banner_timeout'], 30)
                    self.assertGreater(options['timeout'], options['banner_timeout'])
                    self.assertEqual(options['auth_timeout'], 8)
