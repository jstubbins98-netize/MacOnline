"""Receive a MacOnline! MacBinary II stream without trusting remote file names."""
import binascii
import os
from pathlib import Path
import time

from sender import ACK, CAN, CRC, NAK, serial_port, write_packet

FORMATS = {'archive': 'MacBinary archive (.bin)', 'data': 'Original data fork',
           'text': 'Plain text (UTF-8)'}


def lengths(header):
    if (len(header) != 128 or header[0] or not 1 <= header[1] <= 63 or
            header[74] or header[82] or header[122:124] != b'\x81\x81' or
            header[120:122] != b'\0\0' or header[99:101] != b'\0\0' or
            binascii.crc_hqx(header[:124], 0) != int.from_bytes(header[124:126], 'big')):
        raise ValueError('Expected a MacOnline! MacBinary II header.')
    data, resource = (int.from_bytes(header[i:i+4], 'big') for i in (83, 87))
    if max(data, resource) > 0xffffff:
        raise ValueError('File exceeds MacBinary II fork limits.')
    return data, 128 + ((data+127)//128 + (resource+127)//128)*128


def save_new(path, payload):
    # Exclusive creation prevents overwrites, even if another app saved first.
    stream = path.open('xb')
    try:
        with stream:
            stream.write(payload)
            stream.flush()
            os.fsync(stream.fileno())
    except BaseException:
        path.unlink(missing_ok=True)
        raise


def read_part(port, size, seconds, stop):
    data = bytearray()
    end = time.monotonic()+seconds
    while len(data)<size and time.monotonic()<end:
        if stop and stop.is_set():
            raise RuntimeError('Transfer cancelled.')
        data.extend(port.read(size-len(data)))
    return bytes(data)


def receive(port, path, mode, progress, stop=None):
    if mode not in FORMATS:
        raise ValueError('Unknown save format.')
    if path.exists():
        raise FileExistsError('Choose a new file name.')
    content = bytearray()
    expected, total, errors = 1, 0, 0
    write_packet(port,bytes([CRC]))
    try:
        while True:
            lead = read_part(port,1,10 if total else 3,stop)
            if lead == b'\x18' and read_part(port,1,1,stop)==b'\x18':
                raise RuntimeError('Macintosh cancelled or could not read the file.')
            if lead == b'\x04':
                if not total or len(content)!=total:
                    raise ValueError('Incomplete file. Nothing was saved.')
                payload = content if mode=='archive' else content[128:128+length]
                if mode=='text':
                    text = payload.decode('mac_roman')
                    if any(ord(c)<32 and c not in '\r\t\n' for c in text):
                        raise ValueError('Not plain text. Receive again as a MacBinary archive.')
                    payload=text.replace('\r\n','\n').replace('\r','\n').encode('utf-8')
                save_new(path,payload)
                break
            if lead == b'\x01':
                frame=read_part(port,132,10,stop)
                block=frame[2:130]
                if (len(frame)==132 and frame[0]^frame[1]==255 and
                        binascii.crc_hqx(block,0)==int.from_bytes(frame[130:], 'big')):
                    if frame[0]==expected:
                        if not total:
                            length,total=lengths(block)
                            if mode!='archive' and not length and total>128:
                                raise ValueError('No data fork. Choose MacBinary archive instead.')
                        if len(content)>=total:
                            raise ValueError('More data than the header declares.')
                        content.extend(block)
                        expected=(expected+1)&255
                        progress(len(content),total)
                        errors=0
                        write_packet(port,bytes([ACK]))
                        continue
                    if total and frame[0]==(expected-1)&255 and block==content[-128:]:
                        write_packet(port,bytes([ACK]))
                        continue
            errors+=1
            if errors >= (10 if total or lead else 30):
                raise TimeoutError('No valid block. Check Send File on the Mac and the serial speed.')
            write_packet(port,bytes([NAK if total or lead else CRC]))
    except (Exception, KeyboardInterrupt):
        try:
            write_packet(port,bytes([CAN,CAN]))
        except OSError:
            pass
        raise
    try:
        write_packet(port,bytes([ACK]))
        port.flush()
    except OSError as exc:
        raise RuntimeError(f'Saved {path}, but confirmation failed.') from exc
    return len(payload)


def receive_file(settings, destination, mode='archive', progress=None, stop=None):
    path = Path(destination).expanduser()
    if path.exists() or not path.parent.is_dir():
        raise ValueError('Choose an unused filename in an existing folder.')
    if progress is None:
        print('Waiting for File > Send File on the Macintosh. Ctrl-C cancels.')
        def progress(done,total):
            print(f'\rReceived {done}/{total} archive bytes',end='',flush=True)
    with serial_port(settings) as port:
        size=receive(port,path,mode,progress,stop)
    return f'Saved {size} bytes to {path}'
