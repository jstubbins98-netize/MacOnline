import io
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import bridge
import installer
from maconline_pi import menu


@unittest.skipIf(bridge.WINDOWS, 'POSIX fake process and /dev/null')
class CompanionTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.executable = self.root / 'tcpser'
        self.config = bridge.Settings('/dev/null')

    def script(self, body):
        self.executable.write_text('#!/bin/sh\n' + body)
        self.executable.chmod(0o700)
        app = bridge.Bridge(self.executable, self.config)
        self.addCleanup(app.close)
        return app

    def test_existing_install_skips_download(self):
        self.script('exit 0')
        with patch.object(installer, 'LOCAL', self.executable), patch('urllib.request.urlopen') as fetch:
            self.assertEqual(installer.ensure_tcpser(), self.executable)
            fetch.assert_not_called()

    def test_bad_download_not_installed(self):
        with patch.object(installer, 'LOCAL', self.executable), patch.object(installer, 'find_tcpser', return_value=None), patch('urllib.request.urlopen', return_value=io.BytesIO(b'bad')):
            with self.assertRaisesRegex(RuntimeError, 'checksum'):
                installer.ensure_tcpser()
            self.assertFalse(self.executable.exists())

    def test_settings(self):
        with patch.object(bridge, 'CONFIG', self.root / 'settings.json'):
            self.config.save()
            self.assertEqual(bridge.Settings.load(), self.config)
            bridge.CONFIG.write_text('broken')
            with self.assertRaisesRegex(ValueError, 'configure'):
                bridge.Settings.load()
        for args in [('wrong',), ('/dev/null', 9601), ('/dev/null', 300, 65536)]:
            with self.assertRaises(ValueError):
                bridge.Settings(*args)

    def test_start_restart_stop(self):
        app = self.script('printf "%s\\n" "$@"\nexec sleep 15')
        app.start()
        self.assertIn('Running', app.status())
        self.assertEqual(app.diagnostics().splitlines(), ['-d','/dev/null','-s','2400','-i','&K0','-p','127.0.0.1:6400','-l','2'])
        first = app.child
        with self.assertRaisesRegex(RuntimeError, 'already'):
            app.start()
        app.restart()
        self.assertIsNotNone(first.poll())
        self.assertTrue(app.running)
        app.stop()
        self.assertEqual(app.status(), 'Stopped')

    def test_menu(self):
        app = self.script('exec sleep 15')
        output = io.StringIO()
        with patch.object(bridge, 'CONFIG', self.root / 'settings.json'), patch('sys.stdout', output), patch('builtins.input', side_effect=['4','/dev/null','9600','6500','1','4','5','2','q']):
            menu(app)
        self.assertEqual(app.settings, bridge.Settings('/dev/null',9600,6500))
        self.assertIn('Running (PID', output.getvalue())
        self.assertIn('Hang up', output.getvalue())
        self.assertFalse(app.running)

    def test_startup_failure_and_missing_device(self):
        app = self.script('echo "port busy" >&2; exit 1')
        with self.assertRaisesRegex(RuntimeError, 'port busy'):
            app.start()
        self.assertIn('Exited', app.status())
        app.settings = bridge.Settings('/dev/maconline-nonexistent')
        with self.assertRaisesRegex(RuntimeError, 'not found'):
            app.start()
