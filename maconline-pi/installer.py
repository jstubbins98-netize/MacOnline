"""Locate or install tcpser without modifying the system PATH."""
import hashlib
import io
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request

REV = 'fe7feff4862406b277e009d14c219f5d16cf1222'
URL = f'https://codeload.github.com/go4retro/tcpser/tar.gz/{REV}'
DIGEST = '8766a1f9631028bd83977716489c536bdd3da2eba6d4ba9d90b93719c80d38da'
EXE_URL = f'https://raw.githubusercontent.com/go4retro/tcpser/{REV}/tcpser.exe'
EXE_HASH = 'b27e6fd74ddd60f0f0fe46fc808ce4212d4cf83055c0470e87c49f300fb99745'
CYG = 'x86_64/release/cygwin/cygwin-3.6.12-1-x86_64.tar.xz'
CYG_HASH = 'b5115799f46d4b10864aaff7a8a1b5e3e7b1bce03727c774f94d678c8dd69275'
WINDOWS = sys.platform == 'win32'
LOCAL = (Path(os.environ.get('LOCALAPPDATA', Path.home())) / 'MacOnline' / 'bin/tcpser.exe'
         if WINDOWS else Path.home() / '.local/share/maconline-pi/tcpser')


def find_tcpser():
    candidates = [LOCAL, shutil.which('tcpser'), Path.home() / 'tcpser' / LOCAL.name]
    if sys.platform == 'darwin':
        candidates.extend(['/opt/homebrew/bin/tcpser', '/usr/local/bin/tcpser'])
    for path in candidates:
        if path and Path(path).is_file() and os.access(path, os.X_OK):
            return Path(path).resolve()
    return None


def download(url, digest):
    with urllib.request.urlopen(url, timeout=45) as response:
        data = response.read(8 * 1024 * 1024)
    if hashlib.sha256(data).hexdigest() != digest:
        raise RuntimeError('Download checksum mismatch. Nothing installed.')
    return data


def windows_files(folder):
    exe = folder / 'tcpser.exe'
    exe.write_bytes(download(EXE_URL, EXE_HASH))
    try:
        runtime = download('https://mirror.clarkson.edu/cygwin/' + CYG, CYG_HASH)
    except OSError:
        runtime = download('https://mirrors.dotsrc.org/cygwin/' + CYG, CYG_HASH)
    with tarfile.open(fileobj=io.BytesIO(runtime), mode='r:xz') as package:
        (folder / 'cygwin1.dll').write_bytes(package.extractfile('usr/bin/cygwin1.dll').read())
    return exe


def build(folder, interactive):
    if sys.platform == 'darwin':
        if subprocess.run(['/usr/bin/xcode-select', '-p'], capture_output=True).returncode:
            raise RuntimeError('Run xcode-select --install in Terminal, then retry.')
    if not shutil.which('cc') or not shutil.which('make'):
        if not interactive or not shutil.which('apt-get') or not shutil.which('sudo'):
            raise RuntimeError('Install a C compiler and make. On Pi OS: sudo apt install build-essential')
        subprocess.run(['sudo', 'apt-get', 'update'], check=True)
        subprocess.run(['sudo', 'apt-get', 'install', 'build-essential'], check=True)
    with tarfile.open(fileobj=io.BytesIO(download(URL, DIGEST))) as package:
        package.extractall(folder, filter='data')
    source = folder / f'tcpser-{REV}'
    result = subprocess.run(['make'], cwd=source, capture_output=True, timeout=300)
    if result.returncode:
        raise RuntimeError('tcpser build failed: ' + result.stderr.decode(errors='replace')[-700:])
    return source / 'tcpser'


def ensure_tcpser(interactive=True):
    existing = find_tcpser()
    if existing:
        return existing
    if interactive:
        print('Downloading and verifying tcpser...', flush=True)
    LOCAL.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=LOCAL.parent) as tmp:
        folder = Path(tmp)
        binary = windows_files(folder) if WINDOWS else build(folder, interactive)
        subprocess.run([binary, '-V'], check=True, timeout=15, capture_output=True,
                       creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
        if WINDOWS:
            (folder / 'cygwin1.dll').replace(LOCAL.with_name('cygwin1.dll'))
        binary.replace(LOCAL)
    return LOCAL
