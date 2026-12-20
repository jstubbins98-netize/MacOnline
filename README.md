# MacOnline! 1.1

A BBS terminal program for the original **Macintosh 128K** and **Macintosh 512K**, written in C against the 64K ROM Toolbox described in *Inside Macintosh* I–III.

Plug a Hayes-compatible modem (or a WiFi modem / serial-to-telnet bridge) into the modem port, launch MacOnline!, and dial your favourite BBS.

## Features

- **80 × 24 VT100 / ANSI-BBS emulation** in 9-point Monaco. The window fits the 512 × 342 screen exactly.
- **IBM PC graphics**: box-drawing characters, shades and blocks are drawn with QuickDraw, so ANSI art menus look right on a 1-bit screen. Accented PC characters are mapped to their Mac equivalents.
- Answers **cursor position (`ESC[6n`)** and **device attribute** queries, so BBS software detects ANSI automatically.
- Bold, underline and inverse text. Scroll regions, insert/delete line and character, and save/restore cursor are supported. Colour codes are ignored because the screen is black and white.
- **Modem or printer port**, 300–19200 bps, 8-N-1 or 7-E-1, optional XON/XOFF flow control. It uses a 2K serial input buffer so it keeps up at 9600 bps.
- **Hayes dialing**: modem setup string, dial prefix and phone number are remembered. Hang Up sends `+++` and `ATH0`. Send Break is also available.
- **Send File…** (Command-Shift-S): stream both forks in a MacBinary II archive over XMODEM-CRC. Stop capture and the companion bridge, choose the Macintosh file, then use the companion’s Receive file tab. See [sending instructions](Manual.md#sending-a-file-to-a-modern-computer).
- **Receive File…** (Command-Shift-R): XMODEM-CRC, checksum fallback and XMODEM-1K downloads. Use 8-N-1, XON/XOFF off and a binary-safe connection. Stop capture first. Supply the exact byte length to remove padding or leave it blank to keep complete blocks. Command-period cancels. See [the manual](Manual.md#receiving-a-file-by-xmodem).
- **Capture to file**: incoming text is saved as a plain TEXT file with escape codes removed.
- **Copy Screen** puts the screen on the Clipboard. **Paste to Host** types the Clipboard to the BBS.
- Status line showing the port, speed, format, echo and capture state.
- Desk accessories, a Finder icon, and a settings file saved next to the application.

## Calling a modern Internet BBS

1. Attach a Hayes-compatible Wi-Fi modem or serial-to-Telnet bridge with an appropriate Macintosh cable. For an emulator you need serial forwarding to a compatible bridge; mounting the disk alone does not give the Mac Internet access.
2. In **File → Settings…**, match the adapter's serial speed and port. Use 8-N-1 and IBM PC graphics for ANSI boards. With capture and local echo off and no call active, click **OK & Wi-Fi… → Test Modem**. Check for `OK`, confirm the serial menu command (`AT+CONFIG` for Zimodem), and click **Start Setup**. Follow the modem’s prompts to join Wi-Fi and save its Telnet settings.
3. Open **Connect → Internet BBS…** (Command-Shift-I with the original settings). Enter the board's DNS hostname or IPv4 address and TCP port (default 23). Use the port advertised by the board, not the serial speed.
4. Confirm the adapter's dial command, usually `ATDT` or `ATD`. Click **Dial**. For example, `bbs.example.org` and `2323` would send `ATDTbbs.example.org:2323` followed by Return. This is an example address, not a live board. No `ATZ` is sent. The host, port and command are saved separately from telephone dialing.
5. Wait for the modem's `CONNECT` and the board's greeting. Sign off before **Connect → Hang Up**. Telnet is unencrypted; don't reuse sensitive passwords.

The adapter handles DNS, TCP and Telnet options. This is not a native TCP/IP, SSH or web client. Modems without a serial setup menu require their manufacturer’s setup procedure.

## Keyboard

The original Mac keyboard has no Control or Esc key, so:

| You press | MacOnline! sends |
|---|---|
| Command-letter | Control-letter (e.g. Command-C = Ctrl-C) |
| Command-[ | Esc |
| Command-Shift-letter | the menu shortcut (e.g. Command-Shift-Q = Quit) |
| Backspace | BS (or DEL; see Settings) |
| Enter | Return |
| Arrow keys (keypad / Mac Plus keyboard) | VT100 cursor keys |
| Keypad Clear | Esc |

If you turn off **Command key acts as Control key** in Settings, Command-letter works as a normal menu shortcut again. Command keys that don't match a menu still send Control codes.

## Menus

- **File**: Settings…, Start Capture…, Stop Capture, Receive File…, Send File…, Quit
- **Edit**: Copy Screen, Paste to Host (and the standard items for desk accessories)
- **Connect**: Dial…, Hang Up, Send Break, Send Escape, Clear Screen, Reset Terminal, Internet BBS…

## Building

In the original workspace run `./maconline/build-local.sh` from the project root.
This uses the local Retro68 GCC 16.1.0 installation and Multiversal interfaces.
The compiler is not included in the source repository. For a separate installation, follow the instructions below.

Use Python 3.6+, CMake 3.13+ and a [Retro68](https://github.com/autc04/Retro68) 68K toolchain with `--mac-flat` linker support and Macintosh Toolbox headers.

```sh
# From maconline/, after building Retro68
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=/path/to/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake
cmake --build build --target MacOnline_raw
```

This writes **`build/MacOnline.raw.bin`**. Retro68 links the 68000 code,
initialized data and runtime relocation information directly into a flat file.
There is no ELF or MacBinary header. This is not a boot image or a
double-clickable application. A custom loader must supply the classic Mac
runtime environment and make the menus, dialogs and alerts from `MacOnline.r`
available to the Resource Manager.

For a real Mac or a Finder-based emulator, run `cmake --build build`
to produce the raw image **and** the packaged outputs in `build/`:

- `MacOnline.bin`: MacBinary, for transferring to a real Mac
- `MacOnline-400K.dsk`: single-sided 400K MFS application disk for original Macs. To build just this disk and its prerequisites, run `cmake --build build --target MacOnline_400K`.
- `MacOnline.dsk`: 800K HFS application disk for later systems
- `MacOnline.APPL`: the application data fork (empty on Linux); the code is in the separate resource fork. Use the MacBinary package or disk image for transfers.

The code is plain 68000, uses no Color QuickDraw, `WaitNextEvent`, HFS-only calls, or hierarchical menus, and keeps its memory needs small for the 128K's application heap.

**THINK C / Symantec C:** add the `.c` files in `src/` to a project, define `MACONLINE_OLD_NAMES` (this maps the newer routine names to the original ones, such as `GetDItem` and `SetIText`), and build the resources from `MacOnline.r` with Rez or recreate them in ResEdit.

## Running it on a real 128K or 512K

- **Try it in an emulator first.** Launch was verified with the Infinite Mac Mini vMac 128K core on System 1.0, 1.1 and 2.0. Physical hardware and modem communication have not been tested. Choose an emulator with serial support for modem tests.
- **Floppy format:** Boot from a compatible System disk, then insert a working copy of `MacOnline-400K.dsk` using a disk emulator or a suitable Macintosh 400K drive and image writer. Open **MacOnline!** in the Finder. Neither image includes system software. Keep your working copy outside `build/` so rebuilding cannot overwrite your settings or captures.
- **Modem cable:** use a standard Mac-to-modem cable (DB-9 on the 128K/512K).
- If AppleTalk is active, it owns the printer port. Use the modem port.

## Testing on a modern machine

The emulator core (`src/term.c`) is pure C. Its unit tests run anywhere:

```sh
make -C tests          # terminal, modem, dialing and XMODEM tests
make -C tests check    # also type-checks the Toolbox code against stub headers
```

## Source layout

| File | Purpose |
|---|---|
| `src/main.c` | Event loop, menus, window, dialogs, QuickDraw rendering, keyboard |
| `src/term.c`, `term.h` | VT100/ANSI emulator and code page 437 translation (portable) |
| `src/internet.c` | Internet BBS address checks and modem command formatting |
| `src/serial.c` | Serial Driver: open, configure, buffer, read, write, break |
| `src/settings.c` | Default settings and the settings file |
| `src/xmodem.c`, `src/receive.c` | XMODEM receiver, serial handshake and binary disk output |
| `src/send.c` | MacBinary II wrapper and XMODEM-CRC sender |
| `src/capture.c` | Capture to TEXT file via Standard File |
| `src/compat.h` | Toolbox includes and old/new routine-name mapping |
| `MacOnline.r` | Menus, dialogs, alerts, icon, Finder bundle |
| `tools/make_icon.js` | Regenerates the icon resource from ASCII art |
| `tests/` | Host unit tests and Toolbox stub headers |
