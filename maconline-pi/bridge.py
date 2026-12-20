"""Configuration and lifecycle for a MacOnline! serial bridge."""
from dataclasses import asdict, dataclass
import sys
import re
from serial.tools import list_ports
import json
import os
from pathlib import Path
import subprocess
import tempfile

WINDOWS = sys.platform == 'win32'
DEFAULT = 'COM1' if WINDOWS else ('/dev/cu.usbserial' if sys.platform == 'darwin' else '/dev/ttyUSB0')
CONFIG = Path.home() / '.config/maconline-pi/settings.json'
RATES = (300, 1200, 2400, 4800, 9600, 19200)


def adapters():
    if WINDOWS or sys.platform == 'darwin':
        for port in sorted(list_ports.comports()):
            yield port.device
        return
    seen = set()
    for pattern in ('serial/by-id/*', 'ttyUSB*', 'ttyACM*', 'serial0'):
        for path in sorted(Path('/dev').glob(pattern)):
            if path.is_char_device() and path.resolve() not in seen:
                seen.add(path.resolve())
                yield str(path)


def serial_name(name):
    if WINDOWS:
        if not re.fullmatch(r'COM[1-9][0-9]{0,3}', name, re.I):
            raise ValueError('Choose a Windows serial port such as COM3.')
        return '/dev/ttyS' + str(int(name[3:])-1)  # tcpser.exe uses Cygwin numbering
    if not name.startswith('/dev/') or '..' in name.split('/'):
        raise ValueError('Enter an absolute serial device path under /dev/.')
    return name


@dataclass(frozen=True)
class Settings:
    device: str = DEFAULT
    baud: int = 2400
    port: int = 6400

    def __post_init__(self):
        if not isinstance(self.device, str):
            raise ValueError('Invalid device name.')
        serial_name(self.device)
        if type(self.baud) is not int or self.baud not in RATES:
            raise ValueError(f'Choose one of these speeds: {RATES}')
        if type(self.port) is not int or not 1024 <= self.port <= 65535:
            raise ValueError('Local port must be between 1024 and 65535.')

    @classmethod
    def load(cls):
        if not CONFIG.exists():
            devices = list(adapters())
            return cls(devices[0]) if len(devices) == 1 else cls()
        try:
            return cls(**json.loads(CONFIG.read_text()))
        except (TypeError, ValueError) as exc:
            raise ValueError(f'Invalid settings in {CONFIG}: {exc}. Use --configure to replace.') from exc

    def save(self):
        CONFIG.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=CONFIG.parent) as tmp:
            path = Path(tmp) / 'settings.json'
            path.write_text(json.dumps(asdict(self), indent=2) + '\n')
            path.replace(CONFIG)

    def command(self, binary):
        return [str(binary), '-d', serial_name(self.device), '-s', str(self.baud), '-i', '&K0',
                '-p', f'127.0.0.1:{self.port}', '-l', '2']


def claim_device(device):
    # Use the device number so /dev/serial/by-id aliases share a lock.
    number = device.upper() if WINDOWS else Path(device).stat().st_rdev
    CONFIG.parent.mkdir(parents=True, exist_ok=True)
    lock = (CONFIG.parent / f'port-{number}.lock').open('a+b')
    try:
        if WINDOWS:
            import msvcrt
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError as exc:
        lock.close()
        raise RuntimeError('Serial port busy. Stop the other companion session first.') from exc
    return lock


class Bridge:
    def __init__(self, binary, settings):
        self.binary = binary
        self.settings = settings
        self.child = None
        self.log = self.lock = None

    @property
    def running(self):
        active = self.child is not None and self.child.poll() is None
        if not active and self.lock:
            self.lock.close()
            self.lock = None
        return active

    def status(self):
        if self.running:
            return f'Running (PID {self.child.pid})'
        if self.child is not None:
            return f'Exited (code {self.child.returncode}) — see diagnostics'
        return 'Stopped'

    def diagnostics(self):
        if not self.log:
            return 'No diagnostics yet.'
        size = os.fstat(self.log.fileno()).st_size
        if WINDOWS:
            self.log.seek(max(0, size - 4096))
            data = self.log.read(4096)
        else:
            data = os.pread(self.log.fileno(), 4096, max(0, size - 4096))
        return data.decode(errors='replace').strip() or 'No errors reported.'

    def start(self):
        if self.running:
            raise RuntimeError('This bridge is already running.')
        device = Path(self.settings.device)
        if not WINDOWS and not device.is_char_device():
            raise RuntimeError(f'{device} not found. Connect the USB serial adapter or change Settings.')
        if not WINDOWS and not os.access(device, os.R_OK | os.W_OK):
            raise RuntimeError(f'No read/write access to {device}. Check dialout group membership.')
        self.close()
        self.log = tempfile.TemporaryFile()
        self.lock = claim_device(self.settings.device)
        options = ({'creationflags': subprocess.CREATE_NO_WINDOW} if WINDOWS else
                   {'start_new_session': True, 'pass_fds': (self.lock.fileno(),)})
        try:
            self.child = subprocess.Popen(self.settings.command(self.binary), stdin=subprocess.DEVNULL,
                                          stdout=self.log, stderr=subprocess.STDOUT, **options)
        except OSError:
            self.close()
            raise
        try:
            code = self.child.wait(timeout=0.7)
        except subprocess.TimeoutExpired:
            return
        raise RuntimeError(f'tcpser exited at startup ({code}): {self.diagnostics()}')

    def stop(self):
        if self.running:
            self.child.terminate()
            try:
                self.child.wait(timeout=3)
            except subprocess.TimeoutExpired:
                self.child.kill()
                self.child.wait()
        self.child = None
        if self.lock:
            self.lock.close()
            self.lock = None

    def restart(self):
        self.stop()
        self.start()

    def close(self):
        self.stop()
        if self.log:
            self.log.close()
            self.log = None
