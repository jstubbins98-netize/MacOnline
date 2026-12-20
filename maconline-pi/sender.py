"""Direct, binary-safe XMODEM sender for MacOnline! 1.1 on desktop computers."""
import binascii
from contextlib import contextmanager
import serial
from pathlib import Path
import time

from bridge import claim_device

LIMIT = 350 * 1024
ACK, NAK, CAN, CRC = 6, 21, 24, ord('C')


def check_macbinary(data):
    if (len(data) < 128 or data[0] or not 1 <= data[1] <= 63 or
            data[74] or data[82] or any(c < 32 or c == 58 for c in data[2:2+data[1]])):
        raise ValueError('Invalid MacBinary header. Raw binaries and disk images are not supported.')
    crc = int.from_bytes(data[124:126], 'big')
    if (crc or data[122] or data[102:106] == b'mBIN') and crc != binascii.crc_hqx(data[:124], 0):
        raise ValueError('MacBinary header checksum failed.')
    forks = [int.from_bytes(data[i:i+4], 'big') for i in (83, 87)]
    if not any(forks) or (data[65:69] == b'APPL' and not forks[1]):
        raise ValueError('Missing MacBinary file contents or application resource fork.')
    sizes = [int.from_bytes(data[120:122], 'big'), *forks, int.from_bytes(data[99:101], 'big')]
    end = 128
    for size in sizes:
        if size:
            end = ((end + 127) // 128) * 128 + size
    if not end <= len(data) <= ((end + 127) // 128) * 128:
        raise ValueError('MacBinary fork lengths do not match the file.')


def prepare(path):
    path = Path(path).expanduser()
    if not path.is_file():
        raise ValueError('Choose a regular file on the Pi.')
    with path.open('rb') as source:
        data = source.read(LIMIT + 1)
    if len(data) > LIMIT:
        raise ValueError('File exceeds the 350 KiB (358400 byte) limit.')
    if not data:
        raise ValueError('File is empty.')
    ext = path.suffix.lower()
    if ext in ('.bin', '.macbin'):
        check_macbinary(data)
        return 'MacBinary (requires a Macintosh decoder)', data
    if ext not in ('.txt', '.md', '.csv'):
        raise ValueError('Use UTF-8 text (.txt, .md, .csv) or a MacBinary archive (.bin, .macbin).')
    try:
        text = data.decode('utf-8-sig').replace('\r\n', '\n').replace('\n', '\r')
        if not text or any(not c.isprintable() and c not in '\r\t\xa0' for c in text):
            raise ValueError('Not a plain text file: empty or contains control characters.')
        return 'Mac Roman text with Macintosh line endings', text.encode('mac_roman')
    except UnicodeError as exc:
        raise ValueError('Use UTF-8 text containing only Mac Roman characters.') from exc


@contextmanager
def serial_port(settings):
    with claim_device(settings.device):
        with serial.Serial(settings.device, settings.baud, timeout=0.15, write_timeout=10,
                           exclusive=True) as port:
            port.reset_input_buffer()
            yield port


def write_packet(fd, packet):
    if fd.write(packet) != len(packet):
        raise OSError('Incomplete serial write.')


def reply(fd, expected, seconds, stop=None):
    deadline = time.monotonic() + seconds
    cancel = False
    while time.monotonic() < deadline:
        if stop and stop.is_set():
            write_packet(fd, bytes([CAN, CAN]))
            raise RuntimeError('Cancelled. Press Command-period if the Mac is still waiting.')
        raw = fd.read(1)
        if not raw:
            continue
        if raw[0] == CAN and cancel:
            raise RuntimeError('Macintosh cancelled the transfer. Check disk space and byte count.')
        cancel = raw[0] == CAN
        if raw[0] in expected:
            return raw[0]
    return None


def transmit(fd, data, progress, wait=90, stop=None):
    mode = reply(fd, (CRC, NAK), wait, stop)
    if mode is None:
        raise TimeoutError('No XMODEM request. Check Receive File, the cable and baud rate.')
    for index, offset in enumerate(range(0, len(data), 128), 1):
        payload = data[offset:offset+128].ljust(128, b'\x1a')
        seq = index & 255
        trailer = (binascii.crc_hqx(payload, 0).to_bytes(2, 'big') if mode == CRC
                   else bytes([sum(payload) & 255]))
        frame = bytes([1, seq, 255-seq]) + payload + trailer
        for _ in range(10):
            write_packet(fd, frame)
            if reply(fd, (ACK, NAK), 12, stop) == ACK:
                break
        else:
            raise RuntimeError('Too many retries. Check the serial link and start again.')
        progress(min(offset + 128, len(data)))
    # MacOnline! closes and flushes the file before this last ACK. Do not
    # retransmit EOT into its terminal if the final acknowledgement is lost.
    write_packet(fd, b'\x04')
    if reply(fd, (ACK, NAK), 30, stop) != ACK:
        raise RuntimeError('No final confirmation. Check the Macintosh before trying again.')


def send_file(settings, path):
    kind, data = prepare(path)
    size = len(data)
    print(f'{kind}\nOriginal size in bytes: {size}\n'
          f'{settings.device} at {settings.baud} baud, 8-N-1. Stop any external bridge first.\n'
          'Check free disk space on the Mac. Use a new file name.')
    if input('Ready to send? [y/N] ').strip().lower() not in ('y', 'yes'):
        print('Not sent.')
        return
    with serial_port(settings) as fd:
        print('Waiting 90 seconds. On MacOnline! 1.1 stop capture, disable XON/XOFF,\n'
              f'choose File > Receive File, enter {size} bytes and save. Ctrl-C cancels.', flush=True)
        try:
            transmit(fd, data, lambda n: print(f'\rAcknowledged {n}/{size} bytes', end='', flush=True))
        except KeyboardInterrupt:
            write_packet(fd, bytes([CAN, CAN]))
            print('\nCancelled. Use Command-period if the Mac is still waiting.')
            return
        print('\nMacintosh confirmed receipt.')
