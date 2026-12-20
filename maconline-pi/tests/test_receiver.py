import binascii
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from threading import Event

from bridge import Settings
from receiver import receive, receive_file
from sender import check_macbinary


def crc(data):
    return binascii.crc_hqx(data,0).to_bytes(2,'big')


def packet(i,block):
    return bytes([1,i,255-i])+block+crc(block)


def header(length):
    h=bytearray(128)
    h[1:3]=b'\x01X'
    h[83:87]=length.to_bytes(4,'big')
    h[122:124]=b'\x81\x81'
    h[124:126]=crc(h[:124])
    return packet(1,h)


class Wire:
    def __init__(self,data):
        self.data=data
        self.sent=bytearray()

    def read(self,n):
        n=min(17,n)
        part,self.data=self.data[:n],self.data[n:]
        return part

    def write(self,data):
        self.sent.extend(data)
        return len(data)

    def flush(self):
        pass


class ReceiveTests(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder=Path(tmp.name)
        self.out=self.folder/'received'

    def test_bad_crc_duplicate_and_padding(self):
        p=packet(2,b'hi\x00\x1a'.ljust(128,b'\0'))
        wire=Wire(header(4)+p[:-2]+bytes(2)+p+p+b'\x04')
        receive(wire,self.out,'data',lambda *_:None)
        self.assertEqual(self.out.read_bytes(),b'hi\x00\x1a')
        self.assertEqual(wire.sent,b'C\x06\x15\x06\x06\x06')

    def test_cancel_and_partial(self):
        for body in (b'\x18\x18',header(2)+b'\x04',packet(1,bytes(128))):
            with self.assertRaises((RuntimeError,ValueError)):
                receive(Wire(body),self.out,'archive',lambda *_:None)
            self.assertFalse(self.out.exists())
        stop=Event();stop.set()
        wire=Wire(b'')
        with self.assertRaises(RuntimeError):
            receive(wire,self.out,'data',lambda *_:None,stop)
        self.assertTrue(wire.sent.endswith(b'\x18\x18'))

    def test_no_replace(self):
        self.out.write_bytes(b'original')
        with self.assertRaises(FileExistsError):
            receive(Wire(b''),self.out,'archive',lambda *_:None)
        self.assertEqual(self.out.read_bytes(),b'original')

    @unittest.skipUnless(hasattr(os,'openpty') and shutil.which('cc') and
                         Path('../maconline/tests/send_link.c').exists(), 'requires adjacent Macintosh sources and POSIX')
    def test_mac_sender(self):
        binary=self.folder/'link'
        subprocess.run(['cc','-std=gnu89','-I../maconline/tests/macstubs','../maconline/tests/send_link.c',
                        '../maconline/src/send.c','-o',binary],check=True)
        for mode,data,resource in [('archive',bytes(range(256))*140+b'\x1a',b'RESOURCE!'),
                                  ('archive',b'',b'APP'), ('text',b'Caf\x8e\r',b''), ('data',b'\x00\x1a',b'')]:
            d,r=self.folder/'data',self.folder/'resource'
            d.write_bytes(data);r.write_bytes(resource)
            m,s=os.openpty()
            proc=subprocess.Popen([binary,d,r],stdin=m,stdout=m)
            try:
                with patch('bridge.CONFIG',self.folder/'config.json'):
                    receive_file(Settings(os.ttyname(s)),self.out,mode,lambda *_:None)
                self.assertEqual(proc.wait(timeout=3),0)
            finally:
                if proc.poll() is None:
                    proc.kill();proc.wait()
                os.close(m);os.close(s)
            result=self.out.read_bytes()
            self.out.unlink()
            if mode=='archive':
                check_macbinary(result)
                self.assertEqual(result[65:73],b'TEXTttxt')
                self.assertEqual(result[128:128+len(data)],data)
                pos=128+((len(data)+127)//128)*128
                self.assertEqual(result[pos:pos+len(resource)],resource)
            else:
                self.assertEqual(result,data if mode=='data' else 'Café\n'.encode())
