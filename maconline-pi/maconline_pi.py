#!/usr/bin/env python3
"""MacOnline! Companion — desktop and terminal controller."""
import argparse
import os
import signal
import subprocess
import sys
import tarfile

try:
    from sender import send_file
except ModuleNotFoundError as exc:
    if exc.name == 'serial':
        sys.exit('Install pySerial first: python -m pip install -r requirements.txt')
    raise
from bridge import Bridge, CONFIG, RATES, Settings, adapters
from receiver import receive_file, FORMATS
from installer import ensure_tcpser, find_tcpser


def configure(old):
    paths = list(adapters())
    print('\nSerial adapters')
    for index, path in enumerate(paths, 1):
        print(f'  {index}. {path}')
    if not paths:
        print('  None detected. You can still enter a device path.')
    entry = input(f'Number or device [{old.device}]: ').strip()
    if entry.isdecimal():
        if not 1 <= int(entry) <= len(paths):
            raise ValueError('No such adapter number.')
        entry = paths[int(entry)-1]
    print('Speeds:', ', '.join(map(str, RATES)))
    baud = int(input(f'Baud [{old.baud}]: ').strip() or old.baud)
    port = int(input(f'Local listener port [{old.port}]: ').strip() or old.port)
    result = Settings(entry or old.device, baud, port)
    result.save()
    print('Saved:', CONFIG)
    return result


def menu(bridge):
    while True:
        cfg = bridge.settings
        print(f'\nMacOnline! Companion  |  {bridge.status()}\n'
              f'{cfg.device}  •  {cfg.baud} baud  •  8-N-1  •  127.0.0.1:{cfg.port}\n'
              '1 Start   2 Stop   3 Restart   4 Settings\n'
              '5 Status  6 Diagnostics   7 Send file   8 Receive file   Q Quit and stop')
        choice = input('Choose: ').strip().lower()
        try:
            if choice == '1':
                bridge.start()
                print('On the Mac, match the speed and type AT followed by Return. Look for OK.')
            elif choice == '2':
                bridge.stop()
            elif choice == '3':
                bridge.restart()
            elif choice == '4':
                if bridge.running:
                    print('Hang up on the Mac and stop the bridge before changing settings.')
                else:
                    bridge.settings = configure(cfg)
            elif choice == '5':
                print('tcpser:', bridge.binary, '\nDetected adapters:', ', '.join(adapters()) or 'none')
            elif choice == '6':
                print(bridge.diagnostics())
            elif choice == '7':
                if bridge.running:
                    print('Hang up on the Mac and choose 2 Stop before sending a file.')
                else:
                    path = input('Local file path (blank to cancel): ').strip()
                    if path:
                        send_file(cfg, path)
            elif choice == '8':
                if bridge.running:
                    print('Hang up on the Mac and choose 2 Stop before receiving a file.')
                    continue
                print('Choose File > Send File on the Mac. Archive preserves both forks.')
                path = input('New destination path (blank to cancel): ').strip()
                if path:
                    mode = input('Save as archive, data or text [archive]: ').strip().lower() or 'archive'
                    if mode not in FORMATS:
                        raise ValueError('Choose archive, data or text.')
                    try:
                        print('\n' + receive_file(cfg,path,mode))
                    except KeyboardInterrupt:
                        print('\nCancelled.')
            elif choice == 'q':
                return
            else:
                print('Use 1 through 8 or Q.')
        except (RuntimeError, ValueError, OSError) as exc:
            print('Error:', exc)


def interrupt(signum, frame):
    raise KeyboardInterrupt


def tk_help():
    version = f'{sys.version_info.major}.{sys.version_info.minor}'
    message = f'Python {version} cannot load Tk ({sys.executable}).'
    if sys.platform == 'darwin':
        message += (f'\nFor Homebrew Python, try: brew install python-tk@{version}'
                    '\nIf unavailable, use Python 3.13 with matching Tk in a new environment (see README.md).')
    else:
        message += '\nInstall Tk support for this Python interpreter.'
    return message + f'\nTest: "{sys.executable}" -m tkinter\nTerminal mode: "{sys.executable}" maconline_pi.py --cli'


def main(default_gui=False):
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument('--install', action='store_true', help='ensure tcpser is available and exit')
    actions.add_argument('--check', action='store_true', help='inspect installation and adapters without installing')
    actions.add_argument('--configure', action='store_true', help='create or repair settings')
    actions.add_argument('--run', action='store_true', help='start immediately and stay in the foreground')
    actions.add_argument('--send', metavar='FILE', help='send a small file directly to MacOnline! 1.1')
    actions.add_argument('--gui', action='store_true', help='open the Tk desktop interface')
    actions.add_argument('--cli', action='store_true', help='open the terminal menu')
    actions.add_argument('--receive',metavar='DEST',help='receive a Macintosh file to a new local path')
    parser.add_argument('--format',choices=FORMATS,help='receive format (default: archive)')
    args = parser.parse_args()
    if args.format and not args.receive:
        parser.error('--format requires --receive')
    if args.check:
        binary = find_tcpser()
        print('tcpser:', binary or 'not installed')
        print('Serial adapters:', ', '.join(adapters()) or 'none')
        print('Settings:', Settings.load())
        return 0 if binary else 1
    if hasattr(os, 'geteuid') and os.geteuid() == 0:
        raise RuntimeError('Please run as a regular account, without sudo.')
    desktop = default_gui or sys.platform in ('darwin','win32') or os.environ.get('DISPLAY')
    if args.gui or (not any(vars(args).values()) and desktop):
        try:
            import tkinter as tk
        except ImportError:
            sys.exit(tk_help())
        from desktop import launch
        try:
            launch()
        except tk.TclError as exc:
            sys.exit(f'Cannot open Tk: {exc}. Use --cli for a terminal session.')
        return 0
    if args.configure:
        try:
            old = Settings.load()
        except ValueError:
            old = Settings()
        configure(old)
        return 0
    if args.receive:
        print('\n' + receive_file(Settings.load(), args.receive, args.format or 'archive'))
        return 0
    if args.send:
        send_file(Settings.load(), args.send)
        return 0
    binary = ensure_tcpser()
    print('tcpser:', binary)
    if args.install:
        return 0
    bridge = Bridge(binary, Settings.load())
    if hasattr(signal, 'SIGHUP'):
        signal.signal(signal.SIGHUP, interrupt)
    signal.signal(signal.SIGTERM, interrupt)
    try:
        if args.run:
            bridge.start()
            print(bridge.status(), '— Ctrl-C to stop.', flush=True)
            code = bridge.child.wait()
            if code:
                raise RuntimeError(f'tcpser exited ({code}): {bridge.diagnostics()}')
        else:
            menu(bridge)
    finally:
        bridge.close()
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (KeyboardInterrupt, EOFError):
        print('\nCompanion closed.')
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, tarfile.TarError) as exc:
        sys.exit(f'MacOnline! Companion: {exc}')
