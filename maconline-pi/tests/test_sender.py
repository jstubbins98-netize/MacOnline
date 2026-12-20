import binascii
import io
import os
from pathlib import Path
import select
import tempfile
import threading
import unittest
from unittest.mock import patch

from bridge import Settings, claim_device
from sender import LIMIT, prepare, serial_port, transmit
from maconline_pi import menu


class FileChecks(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def test_text(self):
        path = self.root / 'notes.txt'
        path.write_bytes('Café\r\nNew\n'.encode())
        self.assertEqual(prepare(path)[1], b'Caf\x8e\rNew\r')
        path.write_bytes(b'a'*LIMIT)
        self.assertEqual(len(prepare(path)[1]), LIMIT)

    def test_refusals(self):
        for name, payload in [('x.txt', b''), ('x.md', b'\0bad'), ('x.png', b'png'),
                              ('x.bin', bytes(256)), ('x.txt', '🦊'.encode()), ('x.csv', b'a'*(LIMIT+1))]:
            path = self.root / name
            path.write_bytes(payload)
            with self.subTest(name=name), self.assertRaises(ValueError):
                prepare(path)

    def test_macbinary(self):
        path = self.root / 'doc.bin'
        data = bytearray(256)
        data[1:5] = b'\x03Doc'
        data[65:69] = b'TEXT'
        data[86] = 3
        data[122] = 129
        data[124:126] = binascii.crc_hqx(data[:124], 0).to_bytes(2, 'big')
        data[128:131] = b'abc'
        path.write_bytes(data)
        self.assertEqual(prepare(path)[1], data)
        path.write_bytes(data[:129])
        with self.assertRaisesRegex(ValueError, 'fork'):
            prepare(path)
        data[3] ^= 1
        path.write_bytes(data)
        with self.assertRaisesRegex(ValueError, 'checksum'):
            prepare(path)

    def test_active_bridge(self):
        with patch('maconline_pi.send_file') as send, patch('builtins.input', side_effect=['7','q']), patch('sys.stdout', io.StringIO()) as out:
            from unittest.mock import Mock
            menu(Mock(running=True, settings=Settings()))
            send.assert_not_called()
            self.assertIn('2 Stop',out.getvalue())


@unittest.skipUnless(hasattr(os,'openpty'), 'Needs POSIX pseudo-terminal')
class WireChecks(unittest.TestCase):
    def setUp(self):
        master, slave = os.openpty()
        self.addCleanup(os.close, master)
        self.addCleanup(os.close, slave)
        self.master = master
        self.settings = Settings(os.ttyname(slave))
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        config = patch('bridge.CONFIG', Path(tmp.name) / 'settings.json')
        config.start()
        self.addCleanup(config.stop)

    def read(self, size):
        data = b''
        while len(data) < size:
            self.assertTrue(select.select([self.master], [], [], 3)[0])
            data += os.read(self.master, size-len(data))
        return data

    def test_crc_and_checksum(self):
        for crc in [True,False]:
            with serial_port(self.settings) as fd:
                with self.assertRaises(RuntimeError):
                    claim_device(self.settings.device)
                data = bytes(range(130))
                progress = []
                thread = threading.Thread(target=transmit, args=(fd, data, progress.append),daemon=True)
                thread.start()
                os.write(self.master,b'C' if crc else b'\x15')
                for seq,response in [(1,21),(1,6),(2,6)]:
                    block = data[(seq-1)*128:seq*128].ljust(128,b'\x1a')
                    tail = binascii.crc_hqx(block,0).to_bytes(2,'big') if crc else bytes([sum(block)&255])
                    self.assertEqual(self.read(131+len(tail)),bytes([1,seq,255-seq])+block+tail)
                    os.write(self.master, bytes([response]))
                self.assertEqual(self.read(1),b'\x04')
                os.write(self.master,b'\x06')
                thread.join(1)
                self.assertFalse(thread.is_alive())
                self.assertEqual(progress,[128,130])

    def test_cancel_timeout(self):
        with serial_port(self.settings) as fd:
            os.write(self.master,b'\x18\x18')
            with self.assertRaisesRegex(RuntimeError,'cancelled'):
                transmit(fd,b'hello',print)
            with self.assertRaises(TimeoutError):
                transmit(fd,b'hello',print,wait=0.02)
