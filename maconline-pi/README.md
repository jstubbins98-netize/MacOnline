# MacOnline! Companion

Use a modern Mac, Windows PC or Raspberry Pi as a serial modem and file sender for a classic Macintosh. This is a Python desktop app with a Tk interface and an optional terminal menu. MacOnline! on the classic Macintosh still places the calls. Use MacOnline! 1.1 or later for file reception.

## Install and launch

Extract the ZIP and open a terminal in the `maconline-pi` folder. Use a regular user account. Python 3.12 or 3.13 with Tk and pySerial 3.5 is recommended. The `maconline-pi` folder and settings location keep their original names so existing Pi installations can upgrade in place. The download contains source code, not a standalone executable.

### Windows 10 or 11 (x64)

Install 64-bit Python from python.org with the Tcl/Tk component and Python launcher enabled. In PowerShell:

```powershell
py -3 -m pip install -r requirements.txt
py -3 maconline_pi.py --gui
```

After setup you can also double-click `MacOnline.cmd`. Select a COM port such as `COM3` (check Device Manager). For the bridge, the companion automatically maps COM3 to Cygwin `/dev/ttyS2`. File transfers use COM3 directly. The built-in installer downloads the x64 tcpser executable and Cygwin runtime into `%LOCALAPPDATA%\MacOnline\bin`. No system-wide Cygwin installation is required. If a pinned download is unavailable, install a compatible Cygwin tcpser build with its runtime on PATH and relaunch.

### Modern macOS (Intel or Apple silicon)

Install the current universal macOS Python installer from python.org with Tk. Complete its **Install Certificates.command** if needed for downloads. In Terminal:

```sh
python3 -m pip install -r requirements.txt
python3 maconline_pi.py --gui
```

**Homebrew and missing `_tkinter`:** Tk support must match the Python interpreter that created your environment. It is not a pip dependency. For Homebrew Python 3.15, try `brew install python-tk@3.15` if available, then test with `.venv/bin/python -m tkinter`. Close the test window and run `.venv/bin/python maconline_pi.py --gui`.

If the formula is unavailable or the test fails, create a separate environment alongside your existing one from the companion folder:

```sh
brew install python@3.13 python-tk@3.13
"$(brew --prefix python@3.13)/bin/python3.13" -m venv .venv-tk
.venv-tk/bin/python -m pip install -r requirements.txt
.venv-tk/bin/python -m tkinter
# Close the test window, then launch the companion:
.venv-tk/bin/python maconline_pi.py --gui
```

In an IDE, select `.venv-tk/bin/python` as the project interpreter. You can run `desktop.py` directly with this interpreter. Terminal mode (`maconline_pi.py --cli`) does not require Tk.

Use the outgoing serial device, usually `/dev/cu.usbserial-…` or `/dev/cu.usbmodem…`. If tcpser is missing, install Apple’s command line tools with `xcode-select --install` before starting the bridge. The companion also recognizes tcpser in `/opt/homebrew/bin` and `/usr/local/bin`. The bridge runs locally on the modern Mac; connect it to the **classic** Macintosh by serial cable.

### Raspberry Pi OS and Debian Linux

On updated Raspberry Pi OS Bookworm or newer:

```sh
sudo apt update
sudo apt install python3-tk python3-serial build-essential
python3 maconline_pi.py --gui
```

Use `/dev/ttyUSB0`, `/dev/ttyACM0` or a stable `/dev/serial/by-id/…` entry. Over SSH without a desktop, run `python3 maconline_pi.py --cli`. Tk is not required for terminal mode. The CLI installer can request permission to install missing compiler tools on Debian; the GUI never requests sudo.

## Desktop controls

1. Connect the USB serial adapter. Click **Refresh**, select the adapter, and set the speed and listener port. **Save settings** keeps your choices in `~/.config/maconline-pi/settings.json`. Starting or sending also saves the displayed settings.
2. **Modem bridge** shows whether tcpser was found. Click **Install tcpser** to install it, or **Start bridge** to install it if needed and start it. **Stop** and **Restart** interrupt active calls. Keep the window open while connected.
3. **Send file** works even without tcpser installed. Stop the bridge, choose a file, review the converted size and click **Send file**. Within 90 seconds start **File → Receive File…** on MacOnline! 1.1. Enter exactly the size shown. Use **Cancel transfer** to stop. See the file checks below.
4. **Receive file** saves a file sent from the classic Macintosh. Select a format and click **Receive as…**. See the reverse transfer instructions below.
5. **Diagnostics** shows the last action and recent bridge errors. Click **Refresh diagnostics** for the latest output. A running process is not proof the cable works; check for `OK` on the classic Mac.

If no mode is specified, the app opens Tk on macOS, Windows or a Linux graphical display, and otherwise uses the terminal. Use `--cli` to force terminal mode. If Tk fails to start, try `python3 -m tkinter` (Windows: `py -3 -m tkinter`) to check your Python installation.

The companion checks for an existing [go4retro/tcpser](https://github.com/go4retro/tcpser) installation before downloading. macOS and Linux compile pinned upstream source into `~/.local/share/maconline-pi/tcpser`. Windows uses upstream tcpser.exe and `cygwin1.dll` from the Cygwin project. Downloads are checked against pinned SHA-256 digests before use. Internet access is required for installation and BBS calls, but not direct file transfers after installing Python and pySerial.

## Connect the Macintosh (terminal walkthrough)

1. Power down before wiring. Use the Macintosh **Modem** port, a suitable Mac-to-PC null-modem serial transfer cable for your model and a USB-to-RS-232 adapter on the companion computer. The original Macintosh nine-pin port is not a standard PC serial connector. Do not wire RS-232 to GPIO or use a bare TTL lead. See MacOnline! Manual, Appendix B for cable details.
2. Start the companion. Use `--cli` and select **4 Settings**. Pick an adapter by number or type its path. Prefer `/dev/serial/by-id/...` for a stable name. With just one device it is suggested automatically on first use. Otherwise select the correct adapter before starting. Press Enter to accept each displayed default. Settings are saved to `~/.config/maconline-pi/settings.json`.
3. Use **2400 baud** initially, local listener **6400**. The listener is bound to `127.0.0.1`, not the LAN. It is not the board's port. Choose **1 Start** and leave the companion open. Don't run a second copy of tcpser for the same adapter.
4. On the Macintosh choose **File → Settings**, **Modem**, **2400**, **8-N-1**, local echo off and XON/XOFF off. Click OK. Type `AT` followed by Return. Look for `OK`. You can also use Test Modem. Skip `AT+CONFIG`: the Pi manages Wi-Fi.
5. Choose **Connect → Internet BBS**. Enter the board's host and published TCP port, usually 23, and `ATDT`. Click Dial. Telnet is unencrypted; don't reuse sensitive passwords. Sign off and hang up on the Macintosh before stopping the bridge.

## Terminal controls

| Choice | Result |
|---|---|
| 1 Start | Launch tcpser with the displayed settings and `&K0` for no flow control. |
| 2 Stop | Stop the process started by this companion, ending any active call. |
| 3 Restart | Stop and start the bridge. This interrupts a call. |
| 4 Settings | Change adapter, baud rate or listener port while stopped. |
| 5 Status | Refresh process status, executable location and adapter list. Running does not prove the cable works. |
| 6 Diagnostics | Show the most recent 4 KiB of this run's diagnostics. Serial data tracing is not enabled. |
| 7 Send file | Send a local text file or MacBinary archive directly to MacOnline! 1.1 with XMODEM. Stop the bridge first. |
| 8 Receive file | Save a Macintosh file as a MacBinary archive, original data or UTF-8 text. |
| Q | Stop the bridge and quit. Ctrl-C also exits. |

The controller manages only its own child process, not a separately started bridge. Keep the session open. Disconnecting SSH may end the call. For unattended use, `--run` starts immediately in the foreground and can be used with a process supervisor under your normal user account.

```sh
python3 maconline_pi.py --check      # inspect without installing
python3 maconline_pi.py --install    # find or install only
python3 maconline_pi.py --configure  # edit or repair saved settings
python3 maconline_pi.py --run        # start without the menu
```

## Receiving a file from the classic Macintosh

Use the updated MacOnline! disk with **File → Send File…**. Older builds with only Receive File cannot send. The companion and Macintosh communicate directly over the same cable. This is not a BBS upload.

1. Hang up and stop the modem bridge. Close any separate tcpser process. Match the serial device and speed on both machines. On the Macintosh choose 8-N-1, turn XON/XOFF off, and stop text capture.
2. On the Macintosh choose **File → Send File…** (normally Command-Shift-S), select the file, and click Open. The Mac waits up to 90 seconds. Keep the source disk mounted.
3. On the modern computer, select **Receive file** and the desired format. Click **Receive as…** and choose an unused destination. The companion never uses an incoming file name to select a path. It refuses to replace existing files.
4. Wait for **Saved** and the Macintosh confirmation before restarting the bridge. The progress count includes the 128-byte MacBinary header and fork padding. The saved file can be smaller. No manual length entry is needed.

| Format | Use it for |
|---|---|
| MacBinary archive (`archive`, default) | Preserve the data and resource forks, name, Finder type, creator, flags and dates. Choose this for applications, formatted documents and backups. A MacBinary decoder is needed to restore a classic file. |
| Original data fork (`data`) | Save just the data bytes, without padding or character conversion. Good for extracting a package previously downloaded with Receive File. |
| Plain text (`text`) | Convert Mac Roman text with classic Return line endings to modern UTF-8 text. Use for text captures, not MacWrite documents. |

Press **Cancel transfer**, Ctrl-C in the terminal, or Command-period on the Mac to abort. If a disk save or confirmation fails, check the destination before retrying. A transfer uses XMODEM-CRC with 128-byte blocks, retry and duplicate detection. The sender streams a MacBinary II package without making a copy on the Macintosh disk. The companion buffers it before saving. The 350 KiB limit applies only in the other direction; here each fork can be up to 16,777,215 bytes. At 2400 baud allow several minutes for a large file.

Terminal users can choose **8 Receive file** or run directly, without installing tcpser:

```sh
python3 maconline_pi.py --receive Backup.bin
python3 maconline_pi.py --receive Notes.txt --format text
python3 maconline_pi.py --receive Picture.dat --format data
```

On Windows substitute `py -3` for `python3`. Run only one receive command per file.

## Sending a file from the companion to MacOnline! 1.1

This is a **direct serial transfer**, not a BBS upload. Use the same USB adapter and Mac cable as the bridge. It works offline and needs only pySerial. XMODEM sends the contents, not the name or length.

1. Sign off any BBS call, hang up, and select **2 Stop** on the companion computer. Close any other terminal or independently started tcpser using the port. The companion refuses to interrupt its own active bridge. No modem or router configuration is needed.
2. On the Macintosh, stop text capture. Under **File → Settings…**, select the connected port, the same baud rate as the Pi, **8-N-1**, and **XON/XOFF off**. Check that the destination disk has enough free space, including room for filesystem overhead. If an archive needs decoding, allow space for the extracted files too.
3. On the Pi, choose **7 Send file**, enter the path on the companion computer (without quotation marks), and review the type, device and byte count. Type **y** and press Enter. Start the companion sender **before** the Mac receiver.
4. Within 90 seconds, choose **File → Receive File…** on the Mac (normally Command-Shift-R). Enter the **Original size in bytes** printed by the companion, without commas. Use this number even if the source file had another size. Choose a new name and save. Do not leave the count blank: XMODEM pads its final 128-byte block.
5. Watch the acknowledged byte count. Wait for **Macintosh confirmed receipt** on the companion computer and `Received` on the Mac. Cancel with Command-period on the Mac or Ctrl-C on the companion computer. If interrupted, check the other end has stopped before trying again. Select **1 Start** when ready to return to modem use.

For direct use without installing or launching tcpser, use the saved adapter settings:

```sh
python3 maconline_pi.py --configure
python3 maconline_pi.py --send ~/Documents/ClubNotes.txt
```

### File checks

- **Size:** 1 through 358,400 bytes (350 KiB) before conversion. This conservative limit targets a 400K disk; a partly full disk can hold less. XMODEM cannot report the Mac's free space to the companion.
- **Text:** `.txt`, `.md` and `.csv` files must be UTF-8 or ASCII. The sender converts line endings to carriage returns and characters to Mac Roman. It rejects binary controls and unrepresentable characters instead of replacing them. The original is untouched. These are plain text, not formatted MacWrite documents.
- **MacBinary:** `.bin` or `.macbin` with a plausible name, header, fork lengths and valid header checksum when supplied. Sent unchanged. Use a MacBinary decoder on the Mac to recover the original file and resource fork. `MacOnline.bin` is a package; `MacOnline.raw.bin` is **not**. A valid package doesn't establish that its contents run on a 128K or 512K Mac. Check software requirements separately.
- **Opening the result:** MacOnline! 1.1 saves a generic binary data file. Use a suitable text importer or decoder that accepts generic files; double-clicking may not work. Renaming a modern format won’t convert it.

The sender uses 128-byte XMODEM blocks, CRC or checksum as requested, and up to ten attempts per block. It waits for the final disk acknowledgement. A timeout after the last block can mean that the file was saved but the reply was lost. Check the Macintosh first.

## If you have trouble

- **No adapter:** Unplug and reconnect the USB adapter, then refresh Status. On Linux, if you see `Permission denied`, check `ls -l /dev/ttyUSB0` and `groups`. For a device owned by the dialout group run `sudo usermod -aG dialout "$USER"`, then log out and back in.
- **Address already in use:** Stop the other bridge or select a different local port above 1023. Don't forward this port through your router.
- **No OK:** Check the modem socket, cable crossover, matching speed and adapter support for serial control lines. Ordinary pseudo-terminals may lack the modem-control operations tcpser requires. If using an older tcpser, check `tcpser -h` for support for `-p [ip address:]port`.
- **OK but no connection:** Check the computer's network, DNS and the board's address. Try the TCP port actually listed by the Sysop.
- **Installation failed:** Check the computer's clock, Internet connection, free space and package manager output. Don't bypass checksum failures. Retry with `--install`.

## Testing

From this directory run `python3 -m unittest discover -s tests -v`. The offline tests use a temporary stand-in bridge process and Linux pseudo-terminals to verify XMODEM, retries, locking and file validation. A hardware check still requires `AT` from the attached Macintosh.
