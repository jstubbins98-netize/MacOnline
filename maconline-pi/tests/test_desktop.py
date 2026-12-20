import os
from pathlib import Path
import sys
import tempfile
import time
import unittest
from unittest.mock import patch, Mock

import bridge


class PlatformChecks(unittest.TestCase):
    def test_windows_device_mapping(self):
        with patch.object(bridge,'WINDOWS',True):
            self.assertEqual(bridge.Settings('COM1').command('tcpser.exe')[2],'/dev/ttyS0')
            self.assertEqual(bridge.Settings('COM12').command('tcpser.exe')[2],'/dev/ttyS11')
            for name in ('COM0','COM','/dev/ttyUSB0'):
                with self.assertRaises(ValueError):
                    bridge.Settings(name)

    def test_mac_adapter(self):
        name='/dev/cu.usbserial-123'
        with patch.object(bridge,'WINDOWS',False), patch.object(sys,'platform','darwin'), patch.object(bridge.list_ports,'comports',return_value=[Mock(device=name)]):
            self.assertEqual(list(bridge.adapters()), [name])
            self.assertEqual(bridge.Settings(name).command('tcpser')[2],name)


@unittest.skipUnless(sys.platform.startswith('linux') and os.environ.get('DISPLAY'), 'Linux with a Tk display')
class DesktopChecks(unittest.TestCase):
    def setUp(self):
        import desktop
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name)
        config = patch.object(bridge,'CONFIG',self.path / 'config.json')
        config.start()
        self.addCleanup(config.stop)
        self.master,slave = os.openpty()
        self.addCleanup(os.close,self.master)
        self.addCleanup(os.close,slave)
        bridge.Settings(os.ttyname(slave)).save()
        self.root = desktop.tk.Tk()
        self.app = desktop.Desktop(self.root)
        self.addCleanup(self.app.close)
        self.addCleanup(self.app.bridge.close)
        self.root.update()

    def until(self,condition):
        end=time.monotonic()+4
        while not condition():
            self.root.update()
            time.sleep(0.01)
            self.assertLess(time.monotonic(),end,self.app.result.get())

    def test_bridge_controls(self):
        ui=self.app
        fake=self.path/'tcpser'
        fake.write_text('#!/bin/sh\necho diagnostic >&2\nexec sleep 30\n')
        fake.chmod(0o700)
        ui.baud.set(9600)
        ui.save.invoke()
        self.assertEqual(bridge.Settings.load().baud,9600)
        with patch('desktop.ensure_tcpser',return_value=fake):
            ui.start.invoke()
            self.until(lambda:not ui.busy)
        self.assertTrue(ui.bridge.running)
        self.assertTrue(ui.pick.instate(['disabled']))
        self.assertTrue(ui.receive.instate(["disabled"]))
        ui.restart.invoke()
        self.until(lambda:not ui.busy)
        ui.diagnostics()
        self.assertIn('diagnostic',ui.log.get('1.0','end'))
        ui.stop.invoke()
        self.until(lambda:not ui.busy)
        self.assertFalse(ui.bridge.running)

    def test_file_controls(self):
        ui=self.app
        ui.tabs.select(1)
        file=self.path/'test.txt'
        file.write_bytes(b'Hi\r\n')
        with patch('desktop.filedialog.askopenfilename',return_value=str(file)):
            ui.pick.invoke()
        self.assertIn('bytes: 3',ui.file_info.get())
        ui.send.invoke()
        self.until(lambda:'Waiting for' in ui.result.get())
        ui.abort.invoke()
        self.until(lambda:not ui.busy)
        self.assertIn('Cancelled',ui.result.get())
        os.set_blocking(self.master,False)
        self.assertEqual(os.read(self.master,2),b'\x18\x18')
        ui.send.invoke()
        self.until(lambda:'Waiting for' in ui.result.get())
        os.write(self.master,b'C')
        import select
        self.until(lambda:select.select([self.master],[],[],0)[0])
        self.assertEqual(os.read(self.master,133)[3:6],b'Hi\r')
        os.write(self.master,b'\x06')
        self.until(lambda:select.select([self.master],[],[],0)[0])
        self.assertEqual(os.read(self.master,1),b'\x04')
        os.write(self.master,b'\x06')
        self.until(lambda:not ui.busy)
        self.assertEqual(ui.bar['value'],100)
        self.assertIn('confirmed',ui.result.get())

    def test_receive_controls(self):
        import select
        from test_receiver import header, packet
        ui=self.app
        ui.tabs.select(2)
        ui.format.current(2)
        target=self.path/'note.txt'
        with patch('desktop.filedialog.asksaveasfilename',return_value=str(target)):
            ui.receive.invoke()
        self.until(lambda:select.select([self.master],[],[],0)[0])
        self.assertEqual(os.read(self.master,1),b'C')
        self.assertTrue(ui.start.instate(['disabled']))
        os.write(self.master,header(3)+packet(2,b'Hi\r'.ljust(128,b'\0'))+b'\x04')
        self.until(lambda:not ui.busy)
        self.assertEqual(target.read_bytes(),b'Hi\n')
        self.assertEqual(ui.in_bar['value'],100)
        self.assertIn('Saved 3 bytes',ui.result.get())
        self.assertTrue(ui.start.instate(['!disabled']))
