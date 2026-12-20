# MacOnline! 1.1 • A Macintosh User’s Manual

## A word before you dial

Suppose you’ve just missed the meeting of your local Macintosh club. You’d like to know what happened. You could telephone the secretary, of course. But it’s eleven o’clock at night.

If the club keeps a computer bulletin board, you can telephone the bulletin board instead. Read the minutes. Leave a note for the secretary. And, if there’s a long list of things to bring to the next meeting, have Macintosh take it down for you.

This book shows you how. You needn’t know a word of computer language. Ask the club for its telephone number or its Internet address. If you’re given a name followed by a colon and a number, you have an Internet address. Keep both parts handy.

**If you’re in a hurry:** Choose [your equipment](#two-ways-to-call), then follow the directions for [an Internet board](#calling-an-internet-board) or [a telephone board](#dial-the-number). Keep the [reference card](#quick-reference-card) beside your Macintosh.

## Contents

| | |
|:--|:--|
| 1 | [Getting ready](#1-getting-ready) |
| 2 | [Your first call](#2-your-first-call) |
| 3 | [At the keyboard](#3-at-the-keyboard) |
| 4 | [Keeping a copy](#4-keeping-a-copy) |
| 5 | [Fitting MacOnline! to your equipment](#5-fitting-maconline-to-your-equipment) |
| 6 | [A trip down the telephone line](#6-a-trip-down-the-telephone-line) |
| 7 | [If something goes wrong](#7-if-something-goes-wrong) |
| A | [The menus](#appendix-a-the-menus) |
| B | [Notes for the disk preparer](#appendix-b-notes-for-the-disk-preparer) |
| B | [Using a Raspberry Pi as a Wi-Fi modem](#using-a-raspberry-pi-as-a-wi-fi-modem) |
| C | [A bulletin board directory](#appendix-c-a-bulletin-board-directory) |
| | [Quick reference card](#quick-reference-card) |

**How to read this book.** Words in **bold** identify things you’ll see on the screen or on the keyboard. Letters in `typewriter face` are things you type or the other computer prints. When we say “type `AT` and press **Return**,” type just the two letters, then press the long key marked Return.

---

## 1. Getting ready

### What you’ll need

- A Macintosh 128K or 512K, its keyboard and mouse, and a working Macintosh startup disk.
- A working copy of the **MacOnline!** application. Look for the little globe with a mouse cord wound about it. If you have only the program files, see [Appendix B](#appendix-b-notes-for-the-disk-preparer) first.
- A little room on an unlocked disk if you wish to keep notes or remember your settings.

### Two ways to call

| What the club gives you | What you’ll need | Choose from Connect |
|---|---|---|
| A telephone number | A Hayes-compatible serial modem, a telephone line and a telephone cord | **Dial…** |
| A host name or IPv4 address and a TCP port | A Hayes-compatible Wi-Fi modem or serial-to-Telnet bridge connected to a network | **Internet BBS…** |

On a real Macintosh you’ll need a suitable modem cable for the original nine-pin serial socket and a power supply for your modem. Pick **one** of the following arrangements.

### Connecting a network modem

Have a Raspberry Pi instead of a modem? Turn to [Using a Raspberry Pi as a Wi-Fi modem](#using-a-raspberry-pi-as-a-wi-fi-modem) for the cable and instructions.

```text
 Macintosh ---- serial cable ---- Wi-Fi modem ))) Internet ---- BBS
```

1. With the equipment switched off, attach the modem to the socket marked with a telephone handset on the back of Macintosh. You won’t need a telephone line.
2. Switch on the modem. Look up its serial speed and setup command in its handbook.
3. Start Macintosh and go on to [Opening MacOnline!](#opening-maconline). If the modem isn’t already on your network, see [Setting up a Wi-Fi modem](#setting-up-a-wi-fi-modem).

**Using Infinite Mac?** The disk lets you try the program, but the browser’s own Internet connection doesn’t serve as a modem. To call a board, the emulator must forward its serial port to a bridge that answers Hayes commands. If your emulator doesn’t offer that facility, use a serial-capable emulator with a bridge or a Macintosh with a network modem. See [Appendix B](#using-a-present-day-serial-modem-substitute).

### Connecting a telephone modem

```text
   Macintosh                Modem                  Wall jack
  +---------+             +---------+                 +---+
  |         |  modem      |         |  telephone      |   |
  |     [o] |=============|     LINE|-----------------| o |
  +---------+  cable      +---------+  cord           +---+
```

1. Shut down Macintosh. Switch off both Macintosh and the modem before attaching the cable.
2. Find the socket marked with a telephone handset on the back of Macintosh. This is the **modem port**. Plug the Macintosh end of the modem cable into it. Don’t use the mouse socket.
3. Connect the other end to the modem’s serial socket. Fasten the screws, if supplied.
4. Connect the modem’s **LINE** socket to the telephone wall jack. If the modem has a **PHONE** socket, you may plug your telephone into it. Follow the modem maker’s directions.
5. Switch on the modem. Start Macintosh in the usual way.

> **A word to the household.** Lifting an extension receiver during a call may spoil a message or end the call altogether. Tell the others when you’re using the line. Long-distance charges apply just as they do to a voice call.

### Opening MacOnline!

Keep your original disk in a safe place. Work with a copy. In the Finder, open the disk containing **MacOnline!** and double-click the globe. Or click the globe once and choose **Open** from the Finder’s **File** menu.

A greeting appears in the window. The little blinking rectangle is the **cursor**. It marks the place where the next letter will ordinarily appear. The line along the bottom tells you how Macintosh is set up. On your first visit it should look much like this:

```text
 Modem port 2400 8-N-1  ANSI
```

MacOnline! opens the serial port as soon as it starts. **It hasn’t made a telephone call.** The number 2400 tells you how fast Macintosh is prepared to talk to the modem. It doesn’t mean another computer has answered.

### A rehearsal without a telephone call

Try this with either kind of modem. Leave it attached, switched on and idle. A telephone modem needn’t be plugged into the wall jack for this rehearsal.

1. Point to **File** in the menu bar. Hold down the mouse button, move the pointer down to **Settings…**, and release the button.
2. Click **Modem** and the speed specified in your modem handbook. For a 1200-bit-per-second modem, for instance, click **1200**. Choose **8-N-1** unless the handbook says otherwise. Leave **Local echo** unchecked.
3. Click **OK**. Check the bottom line for your new speed.
4. Type `AT` and press **Return**. Don’t put a space between the letters.

A Hayes-compatible modem with word replies turned on should answer:

```text
AT
OK
```

The `AT` means “attention.” The `OK` is the modem speaking for itself. Some modems print only the answer, or the numeral `0` instead of `OK`. See your modem handbook. If nothing happens, turn to [Chapter 7](#7-if-something-goes-wrong) before you dial.

### Setting up a Wi-Fi modem

If your modem has a setup menu that you call up with an `AT` command, you can do the whole job from Macintosh.

1. Hang up any call. Stop capture and leave **Local echo** unchecked. Choose **File → Settings…**, select the proper socket, speed and format, and click **OK & Wi-Fi…**. This applies your settings just as **OK** does. **Cancel** in the next box leaves those settings in place.
2. Click **Test Modem**. Macintosh sends `AT` and waits about three seconds for an answer. `OK` (or `0`) means the serial connection works. It doesn’t mean the modem has joined a network.
3. Check **Setup command** against your handbook. `AT+CONFIG` is an example for Zimodem. Replace it if necessary. Use one command of up to 63 printable ASCII characters beginning with `AT`. Leave off the Return. Don’t put a password in this box.
4. Click **Start Setup**. The box goes away and the modem’s replies appear in the terminal. If it answers `ERROR`, check the command in the handbook. If the modem uses a Web page instead of a serial menu, use the maker’s instructions.
5. At the modem’s own prompts, choose your network, enter the password if asked, select Telnet mode for Telnet boards, and save and leave the menu. MacOnline! doesn’t store the command or your answers in its settings. Some modems print what you type, so keep capture off and clear the screen afterward.
6. Wait for the modem to report that it has joined the network. You’re ready to [call an Internet board](#calling-an-internet-board).

---

## 2. Your first call

### Find out about the board

A computer bulletin board is often called a **BBS**, short for bulletin board system. The person in charge is the **system operator**, or **Sysop**. For an Internet board, ask for its Telnet host name and TCP port, then skip to [Calling an Internet board](#calling-an-internet-board). For a telephone board, ask for the telephone number, hours, speeds accepted, and character format. Ask, too, whether the board welcomes first-time callers and whether there’s a charge.

Here’s a sample entry. The number is fictitious. Substitute the number of your own board.

```text
   Macintosh Club Board                  555-0142
   Evenings and weekends                 1200    8-N-1
   New callers: type NEW at the name question.
```

Set the proper speed and format in **File → Settings…**. With a modem that uses a fixed speed between itself and Macintosh, use that speed even if the telephone connection is slower.

### Calling an Internet board

Suppose the club secretary writes `bbs.example.org:2323` on a slip of paper. The colon divides the address into two parts. The name on the left goes in the first box. The number on the right goes in the second. Leave the colon on the slip of paper. Macintosh will put it back for you.

1. Choose **Settings…** from **File**. Match the modem’s serial speed. For an illustrated bulletin board try **8-N-1** and **IBM PC (ANSI) graphics**. Click **OK**.
2. Choose **Internet BBS…** from **Connect**, or press **Command-Shift-I** with the original keyboard settings.

   ```text
   +--------------------------------------------------+
   | Internet BBS via Wi-Fi modem or serial bridge     |
   |                                                  |
   | BBS host:       [bbs.example.org               ] |
   | TCP port:       [2323  ] Telnet usually uses 23. |
   | Dial command:   [ATDT                          ] |
   |                                                  |
   | Example: ATDTbbs.example.org:2323                |
   |                           ( Cancel )  (( Dial )) |
   +--------------------------------------------------+
   ```

3. Substitute the address of your own board. **The example is fictitious.** You may use an IPv4 address in place of the name. Don’t include `telnet://`, a slash, or a port number in **BBS host**.
4. MacOnline! suggests **23**, the usual Telnet port. If the club gives you a different number, use it instead. The TCP port identifies the service at the other end. It has nothing to do with the speed in **Settings…**.
5. Check **Dial command** against the modem handbook. Many adapters use `ATDT`. Some use `ATD`. Type only the prefix here. Click **Cancel** if you decide not to call.
6. Click **Dial**. With the entries shown above, Macintosh sends `ATDTbbs.example.org:2323` and a Return. It omits the telephone modem’s `ATZ` setup command, so it won’t reset the adapter before the call.
7. Wait for the modem’s `CONNECT` and the board’s greeting. If the board is quiet after `CONNECT`, press **Return** once. Continue with [Say hello](#say-hello). Don’t dial a telephone number as well.

> **A private word.** Telnet doesn’t encrypt your conversation. Use a password you don’t use elsewhere. Turn off **Local echo** and stop capture before typing it.

### Dial the number

1. Reconnect the telephone line if you disconnected it for the rehearsal. Make sure no one is using the telephone.
2. Choose **Dial…** from the **Connect** menu. Click in a box to change its contents. Drag across the old text and type the new text in its place.

   ```text
   +-----------------------------------------+
   | Phone number:  [555-0142              ] |
   | Modem setup:   [ATZ                   ] |
   | Dial command:  [ATDT                  ] |
   |                                         |
   |                   ( Cancel )  (( Dial ))|
   +-----------------------------------------+
   ```

3. Put just the number in **Phone number**. Include any necessary area code or outside-line digit. Don’t put `ATDT` here a second time.
4. **Modem setup** ordinarily contains `ATZ`, which resets many modems to their stored settings. Leave the box empty if the modem is already set up and you don’t want to reset it.
5. **Dial command** ordinarily contains `ATDT` for tone dialing. If your line requires pulse dialing and your modem supports it, substitute `ATDP`.
6. Check the number once more. Click **Dial** to place the call, or **Cancel** to leave without dialing.

With the sample entries, MacOnline! sends `ATZ` and a Return, waits about a second and a half, then sends `ATDT555-0142` and a Return. It doesn’t wait for an `OK` before proceeding. If your modem needs longer, give the setup command yourself, wait for its answer, and leave **Modem setup** empty.

You may hear the dial tone, the number being dialed, a ring, and a high whistle. Let the modems do the whistling. When they’ve agreed on a speed, you may see `CONNECT` or `CONNECT 1200`.

| If the modem says… | Here’s what to do |
|---|---|
| `BUSY` | Someone else may be using the board. Try again later. |
| `NO DIAL TONE` | Check the line cord and extensions. |
| `NO CARRIER` | The modems didn’t establish a connection, or the call ended. Check the number, hours and speed. |
| `ERROR` | Check the spelling of the setup and dial commands against the modem handbook. |

### Say hello

Wait for the board’s greeting. If you have a connection but no greeting, press **Return** once and wait. Some boards use this first character to learn your speed.

Here’s how a first visit might begin. The board supplies the questions. You supply the answers.

```text
WELCOME TO THE MACINTOSH CLUB BOARD

Your name, or NEW: NEW
First name: Pat
Last name: Bell
How many columns? 80
How many lines? 24
Terminal type? VT100

(R)ead messages   (E)nter a message   (G)oodbye   (?)Help
Your choice? ?
```

This is an example, not a list of commands all boards understand. Some boards act on a single letter. Others wait for **Return**. Follow the directions on your screen. If offered a choice, try **VT100** for text or **ANSI** for illustrated menus. Choose monochrome if asked about color.

If the board asks you to invent a password, choose one you don’t use elsewhere. Turn off **Local echo** and stop any capture before typing it. Don’t be surprised if the cursor stands perfectly still. Many boards deliberately don’t repeat a password.

### Read a notice and leave a reply

On the example board, type `R` at **Your choice?** Select the club notices and follow the directions for reading the next message. At a `More?` question, look for a line telling you how to continue or stop. Often the Space bar brings the next page.

To leave a note, return to the board’s main menu and choose its message command. On our board it’s `E`. Before typing, find out whether the note will be public or private.

```text
To: Secretary
Subject: Thursday's meeting

I can bring a spare disk drive on Thursday.
Shall I bring an extra box of disks as well?

Pat
```

Use the board’s own instructions to finish, review and save the note. A blank line ends a message on some boards. On others it simply leaves a blank line. Wait for the board to say the message has been saved.

### When you’ve finished

1. Choose the **board’s** sign-off command. On the sample board it’s `G` for Goodbye. Answer any final question and wait for the farewell.
2. If the board disconnects, you may see `NO CARRIER`. Otherwise choose **Hang Up** from **Connect**. Don’t type while MacOnline! is hanging up.
3. For an Internet call, check that the adapter reports a disconnect or has returned to command mode. For a telephone call, check that the modem has released the line. On many modems the **OH** (off hook) lamp goes out. If in doubt, follow the modem handbook’s hang-up instructions.
4. Choose **Stop Capture** from **File** if you’re taking notes. Choose **Quit** from **File** to return to the Finder.

> **Important:** Quitting closes the serial port. It does **not** send the modem a hang-up command. Make sure the connection has ended before you leave the desk.

---

## 3. At the keyboard

### Who gets the letters?

When the modem is waiting for instructions, it reads what you type. After it connects, it ordinarily passes your typing along to the other computer. This explains why `AT` gets an `OK` before a call, but might put two quite unwanted letters in the middle of a message afterward.

MacOnline! sends each keystroke as you make it. You aren’t preparing a whole line on Macintosh and mailing it with **Return**. The other computer decides whether **Backspace** can correct a mistake. Moving the mouse won’t move the other computer’s cursor.

### Where are Control and Escape?

Look beside the Space bar for the key bearing the little four-loop emblem. This is the **Command** key. On the original Macintosh keyboard it does double duty in MacOnline!.

When a board says `^C`, it means “hold down Control and press C.” Hold down **Command** instead. Don’t type the circumflex and the letter separately.

| To send | With the original settings, press |
|---|---|
| Control-A through Control-Z | Command and the appropriate letter |
| Escape | Command and the left bracket `[` or choose **Connect → Send Escape** |
| Control-S and Control-Q | Command-S and Command-Q, if the board uses these to pause and resume |
| Return | Return, or Enter on a suitable keypad |
| Backspace | Backspace; see Chapter 5 for Delete |
| Cursor movement | An arrow key, if the keyboard supplies one |

For a **menu command**, hold down **Shift** as well as **Command**. For example, **Command-Shift-D** opens the telephone dial box. **Command-Shift-I** opens **Internet BBS…**. **Command-D** alone sends Control-D, which some computers take to mean “I’m finished.”

If you prefer ordinary Macintosh shortcuts, uncheck **Command key acts as Control key** in **Settings…**. Menu shortcuts then have first choice. A Command combination with no matching menu command can still send a control character.

### Three ways to get a fresh start

- **Clear Screen** erases the window’s 24 lines and puts the cursor in the upper left. It doesn’t ask the board to repeat anything.
- **Reset Terminal** also restores ordinary lettering, the full scrolling area, a visible cursor and normal wrapping at the right edge. It doesn’t reset the modem or erase your saved telephone number.
- **Send Break** sends a special electrical signal for about a quarter of a second. Some computers use it to interrupt work; others disconnect. Use it only when instructed. It isn’t a substitute for Escape.

Neither clearing nor resetting brings back lines that have rolled off the top. For that you’ll want a written record.

---

## 4. Keeping a copy

### A single screenful

Suppose the board has just printed directions to Thursday’s meeting. Choose **Copy Screen** from **Edit** before the directions disappear. MacOnline! puts the text of the current screen on the Macintosh Clipboard, replacing the previous contents. You needn’t select anything with the mouse.

Open the **Note Pad** desk accessory if it’s installed and choose its Paste command. Or finish your call, quit, open a word processor and paste the directions into a document. Save the document before copying something else. **Copy Screen** copies letters, not a picture of the window or the status line.

### A whole bulletin

For a long list, start the recorder *before* asking the board to print the list.

1. Wait for a prompt where the board will wait for you. Choose **Start Capture…** from **File**.
2. In **Save captured text as:** give the document a name such as `Club Minutes`. The suggested name is `BBS Capture`. Choose an unlocked disk with room on it.
3. Use a fresh name. **Saving over an old capture replaces its contents; it doesn’t add to the end.** Click **Save**.
4. Look for **Capturing:** and the document name on the bottom line. Now ask for the bulletin.
5. At the end of the bulletin, choose **Stop Capture** from **File**. Wait for the disk drive to finish before removing the disk.

The document is an ordinary Macintosh **TEXT** file. Open it with a program that reads plain text. The recording starts when you start capture; it doesn’t include earlier lines just because they’re still on the screen.

**What gets written down?** Think of a roll of paper. New letters are written in the order they arrive. Commands to move the cursor or change the lettering aren’t printed. Lines and blocks become simple typewriter marks. A word the board erases may still be on the roll. Your own typing is recorded if the board repeats it or you have **Local echo** turned on.

### Sending a note you’ve already written

Prepare a short plain-text note in a word processor. Copy it to the Clipboard. Open MacOnline!, call the board, and enter its message editor. Wait until it asks for the body of the message. Choose **Paste to Host** from **Edit**.

MacOnline! sends the Clipboard as though you were typing it. Returns go along with the words. A Return at the end may answer the next question, so inspect your note beforehand. Try one short paragraph first. Don’t use **Copy Screen** on the way to the message editor; it will replace your note.

**Paste to Host** and capture are for text. To download a file without changing its contents, use **Receive File…** instead.

### Sending a file to a modern computer

Suppose you’ve saved the club minutes with **Start Capture**. You’d like to read them on another computer. Leave the disk in Macintosh and use the serial cable you already have.

1. Finish the call. Sign off, hang up and choose **Stop Capture**. Stop the modem bridge in MacOnline! Companion. Keep the two computers connected directly by serial cable.
2. Choose **File → Settings…**. Use **8-N-1**, with **XON/XOFF** unchecked. Match the companion’s speed. Save and close your document before sending it.
3. Choose **Send File…** from **File**, or press **Command-Shift-S** with the original keyboard settings. Select your file and click **Open**. The bottom line tells you when Macintosh is waiting. You have about 90 seconds to start the receiver.
4. On the modern computer, open **Receive file**. For the minutes, choose **Plain text (UTF-8)**. Click **Receive as…** and give the copy a new name such as `Club Minutes.txt`. In the companion’s terminal menu, choose **8** instead.
5. Watch the count at the foot of the screen. Keep the disk in the drive. Wait for the companion to confirm that it saved your copy. Your original stays on the Macintosh. To cancel, press **Command-period** or click **Cancel transfer** on the other computer.

**Which kind of copy?** A Macintosh file can have two parts, called *forks*. The data fork may hold the words you typed. The resource fork may hold menus, pictures, or even an entire program. Choose **MacBinary archive** to keep both parts. Choose **Original data fork** only if you want the data unchanged without the resources. **Plain text** converts Macintosh letters and Returns for a modern editor; it won’t turn a formatted word-processing document into plain text.

Macintosh wraps the file in MacBinary II and sends it in checked 128-byte blocks. The receiver reads the lengths from the wrapper. The number sent includes the wrapper and padding, so it may be larger than the document. You needn’t enter a byte count. If you don’t get confirmation, check the copy on the other computer before starting again.

### Receiving a file by XMODEM

Suppose the club has put a picture on its bulletin board. If you ask the board to print the picture’s file as text, you’ll get a screenful of peculiar letters. Ask it to **download** the file instead. Macintosh and the board will check each piece before going on to the next.

1. Before asking for the file, choose **File → Settings…**. Use **8-N-1** and turn **XON/XOFF** off. Keep the usual speed at both ends. Choose **Stop Capture** if you’ve been taking notes. Have an unlocked disk ready with room for the whole file.
2. At the board, choose the file and write down its exact size in **bytes**, if listed. Choose **XMODEM**, **XMODEM-CRC** or **XMODEM-1K**. For a direct serial cable, start the other computer’s XMODEM sender instead. The sender should wait for the receiver to begin.
3. Choose **Receive File…** from **File**, or press **Command-Shift-R** with the original settings. If the command is dimmed, stop capture and check that the port is open.
4. If you know the exact size, type it without commas. Otherwise leave the box **blank**, not zero. Click **Save As…**. Pick a new name and click **Save** to start receiving. MacOnline! won’t replace an existing document.
5. Watch the bottom line for the number of bytes written. To stop before the end, press **Command-period**. MacOnline! asks the sender to cancel and attempts to remove the unfinished file. If the disk is no longer available, check for an incomplete copy before trying again.
6. Wait for the `Received` message with the byte count and name. The terminal is yours again. Check the count before opening the file. Leave the disk in place until the drive stops.

**Why ask for the size?** XMODEM sends complete blocks of 128 or 1,024 bytes, not a file name or an exact length. A 300-byte drawing sent in three 128-byte blocks arrives as 384 bytes. Enter `300` to leave off the last 84 padding bytes. If you don’t know, keep the whole block. Guessing too small can cut off real data. A length that doesn’t fit the number of blocks stops the transfer.

**What gets saved?** MacOnline! writes binary data to one file’s data fork. It doesn’t translate Returns, display the file as text or unpack Macintosh resource forks. For Macintosh programs, request a MacBinary or BinHex package and use a suitable decoder afterward. Receive File handles one file at a time. For the return journey, use **Send File…**.

**If the count stands still:** MacOnline! asks for CRC checking first and tries the older checksum method if the sender doesn’t begin. It requests another copy of a bad block. If retries run out, check the protocol, speed and cable. With a Wi-Fi modem or serial bridge, the entire connection must pass all eight bits unchanged. A Telnet service that changes bytes may work for reading messages but not for downloading files.

---

## 5. Fitting MacOnline! to your equipment

Choose **Settings…** from **File**. A round button lets you choose one item in a group. A square box turns an item on or off. Click **OK** to use the new settings. Click **Cancel** to leave things as they were.

### The three important choices

| Choice | First setting | What to choose |
|---|---|---|
| Port | Modem | The socket to which the cable is actually connected. **Printer** is the alternative if it’s free. |
| Speed | 2400 | 300, 1200, 2400, 4800, 9600 or 19200 bits per second. Match the modem’s serial connection. |
| Format | 8-N-1 | Eight data bits, no parity, one stop bit. Use **7-E-1** for seven data bits, even parity and one stop bit when requested. |

Changing the port, speed, format or flow control causes MacOnline! to close and reopen the serial connection. Make these changes before dialing whenever possible. A speed on the list isn’t a promise that every modem or Macintosh can keep up with it.

### The six check boxes

| Setting | At first | What it does |
|---|---|---|
| **XON/XOFF flow control** | Off | Allows the serial driver to use Control-S and Control-Q to ask for a pause and a fresh start. Use only if the equipment at the other end observes this convention. |
| **Local echo** | Off | Prints your typing on Macintosh as well as sending it. Turn it on if a board doesn’t repeat ordinary typing. Turn it off if you see double. |
| **Command key acts as Control key** | On | Reserves Command-letter for control characters. Add Shift for menu shortcuts. |
| **Backspace sends Delete** | Off | Sends Delete (127) instead of Backspace (8). Try it if the board won’t rub out a mistake. |
| **IBM PC (ANSI) graphics** | On | Interprets extended IBM PC characters as lines, blocks, shading and letters. Use eight data bits for these characters. |
| **Add line feed after carriage return** | Off | Moves down a line on receipt of a carriage return. Try it if each new line is printed on top of the last. Turn it off if lines are double-spaced. |

The last choice concerns what Macintosh **receives**. It doesn’t add a second character to the Return you send.

### How Macintosh remembers

MacOnline! tries to keep a document named **MacOnline! Settings** on the application’s working disk. Clicking **OK** in Settings saves your choices. In the telephone dialog, clicking **Dial** saves the last number, modem setup and dial command. There’s room for 63 characters each in the number and setup, and 31 in the dial command. Longer entries are shortened.

The **Internet BBS…** dialog remembers one host, TCP port and dial command separately. Calling an Internet board won’t erase your telephone number. These entries are saved when you click **Dial** with valid entries, even if the board doesn’t answer. **Cancel** leaves the previous entries alone.

Allow up to 127 characters for a host name, with no more than 63 between dots. The port must be a decimal number from 1 to 65535. The modem command may have up to 31 printable characters. Correct any error in the box and click **Dial** again.

For other boards, use the directory in Appendix C. If the disk is locked or full, changes may work for this visit but be forgotten next time.

To return to the first settings, quit MacOnline!, rename **MacOnline! Settings** in the Finder and open the application again. Keep the old document until you’re satisfied with the new arrangements. Don’t rename the application by mistake.

---

## 6. A trip down the telephone line

### What happens when you type A?

```text
 Your keyboard                                  Club computer
       |                                              ^
       v                                              v
   Macintosh <--> Your modem == telephone == Club modem
       |
       v
   The screen
```

Macintosh gives the letter a number. In the alphabet called **ASCII**, the number for a capital A is 65. The serial port sends the bits of that number one after another. The modem turns the information into sounds that can travel over the telephone. The answering modem turns the sounds back into bits.

If the club computer repeats the A, the letter makes the return trip. That’s why, on a busy board, your typing can take a moment to appear. With local echo turned on, Macintosh prints an A at once. If the board repeats it too, you’ll see `AA`.

### When the other end is on the Internet

The first part of the trip is the same. Macintosh sends letters down the serial cable. Instead of dialing a telephone number, the network modem looks up the host name, opens a TCP connection to the chosen port and, in Telnet mode, exchanges instructions with the board about how to carry the text. MacOnline! draws the letters and pictures as they arrive. A fast Internet connection won’t make the serial cable run faster than the speed you chose.

### A little arithmetic

At 300 bits per second, why don’t you get 300 letters a second? In **8-N-1**, each letter travels with a start bit and a stop bit. That makes ten bits altogether. At 300 bits per second you can receive about 30 letters a second. A full 80-by-24 screen contains 1,920 places. Filling every one at that speed takes about 64 seconds, even before allowing for pauses.

### How the board draws a screen

Some characters are instructions rather than letters. A **carriage return** takes the cursor to the left margin. A **line feed** moves it down. A **bell** makes Macintosh beep. An **Escape** can introduce a whole series of instructions.

For example, a board can send Escape followed by `[2J` to clear the display, then Escape followed by `[5;10H` to put the next letter on line 5, in column 10. MacOnline! follows the directions instead of printing the instructions. That’s what’s meant by *terminal emulation*.

MacOnline! understands a selection of VT100 and ANSI instructions. It can move the cursor, erase part of a line, insert and remove lines or characters, scroll a portion of the screen, and answer inquiries about its cursor position and terminal type. It displays bold, underlined and reversed lettering. It ignores color instructions. It doesn’t imitate every feature of every terminal.

The text is set in nine-point Monaco. Macintosh draws the special IBM line and block characters as little pictures. This is why a border that looks quite handsome on the screen may look like a row of hyphens in your notes.

### While you’re reading

MacOnline! takes turns looking for keystrokes, collecting incoming characters and redrawing the parts of the screen that changed. When memory permits, it sets aside 2,048 bytes to hold incoming characters while Macintosh is busy. During capture it collects 512 bytes at a time before writing a block to disk; **Stop Capture** writes the last part.

Even a large waiting room can fill up. Don’t leave a menu pulled down or a dialog box open while a long bulletin comes in. Wait for the board to ask a question before changing disks or using a desk accessory.

---

## 7. If something goes wrong

Start with the nearest part of the journey. First get an answer from the modem. Then check the telephone line or network. Finally, look at the arrangements made with the board. Change just one thing at a time.

| What you notice | What to try |
|---|---|
| **Internet BBS…** is missing. | Look under **Connect**. If you see only the telephone choices, check that you opened the Internet BBS edition rather than an older disk. |
| The host or port is refused before dialing. | Split the address at the colon. Enter just the name or IPv4 address in the first box and digits in the second. Remove spaces and any `telnet://` prefix. |
| The adapter answers `ERROR`. | Check whether its handbook calls for `ATDT`, `ATD` or another prefix. The prefix must accept a host followed by a colon and port. |
| An Internet call ends in `NO CARRIER`. | Check the adapter’s network connection, the host spelling and the board’s published Telnet port. If given only a web or SSH address, ask the operator for a Telnet address. |
| Peculiar characters appear before the greeting. | Check the adapter’s Telnet mode. If only the picture borders look wrong, check **8-N-1** and **IBM PC (ANSI) graphics** instead. |
| Infinite Mac opens the dialog but `AT` gets no answer. | Check for serial forwarding to a modem bridge. Seeing letters with Local echo on doesn’t establish a connection. |
| **Port closed** appears. | Check the selected socket. A printer or network may be using the printer port. Free the port, then choose **Settings…** and click **OK** to try again. |
| The modem doesn’t answer `AT`. | Check its power and serial cable, not the telephone number. Match the speed and format. Try `AT` followed by Return again. Check whether the modem has been told to suppress replies. |
| You see `AT` but no `OK`. | Turn off Local echo. Seeing your own typing alone doesn’t prove the modem heard it. |
| The modem dials before it finishes resetting. | Empty the Modem setup box. Type the setup command yourself before dialing and wait for the answer. |
| You hear a voice. | Hang up promptly and check the number. Don’t keep redialing. |
| `CONNECT` appears, then nothing. | Wait a moment, press Return once and wait again. Check the board’s sign-on directions. |
| Your screen fills with peculiar letters. | Check the serial speed, then check **8-N-1** against **7-E-1**. If only the borders look odd, check IBM PC graphics and use an eight-bit connection. |
| `HHeelllloo` appears. | Turn off Local echo. |
| Ordinary typing is invisible. | Try Local echo. Leave it off for passwords. |
| Lines overlap or are double-spaced. | Turn **Add line feed after carriage return** on for overlapping lines, off for double spacing. |
| The cursor vanishes or lettering stays reversed. | Choose **Reset Terminal**. Ask the board to display its menu again. |
| A bulletin stops halfway. | Look for a `More?` question. If you stopped output with Control-S and the board supports it, send Control-Q. With the original settings that’s Command-Q, **without Shift**. |
| Letters are missing. | Close dialog boxes promptly. Try a lower speed supported by the modem, or arrange XON/XOFF at both ends. |
| Macintosh beeps and **Capturing:** disappears. | A disk write may have failed. Check free space and the disk. Inspect the document; the last part may be missing. Start a fresh capture under another name. |
| The next call uses yesterday’s settings. | Check that the application disk is unlocked and has space. Save the choices again. |
| **Hang Up** doesn’t release the line. | Some modems use a different escape character or waiting time. Use the modem’s own disconnect procedure. Check the off-hook lamp before leaving. |

**If you need to ask for help**, write down the exact message, including any error number, the modem model, the settings on the bottom line and what you did just before the trouble began. Never include your password.

---

## Appendix A. The menus

A dim command isn’t available just now. Three dots following a command mean Macintosh will ask for more information. The shortcuts below assume **Command key acts as Control key** is checked.

### Apple menu

**About MacOnline!…** identifies the program and gives a reminder about the keyboard. Below it are the desk accessories on your System disk. Click in the MacOnline! window to bring it forward again.

### File menu

| Command | Shortcut | Purpose |
|---|---|---|
| Settings… | | Choose the port and terminal arrangements. |
| Start Capture… | | Name and begin a text recording. |
| Stop Capture | | Finish writing and close the document. |
| Receive File… | Command-Shift-R | [Save one XMODEM download](#receiving-a-file-by-xmodem). |
| Send File… | Command-Shift-S | [Send a file to the companion](#sending-a-file-to-a-modern-computer). |
| Quit | Command-Shift-Q | Finish capture, close the serial port and return to the Finder. Hang up first. |

### Edit menu

| Command | Shortcut | Purpose |
|---|---|---|
| Undo | Command-Shift-Z | For desk accessories that support it. It can’t recall a message you sent. |
| Cut | Command-Shift-X | For desk accessories. |
| Copy Screen | Command-Shift-C | Copy the terminal screen to the Clipboard. |
| Paste to Host | Command-Shift-V | Send Clipboard text to the serial port. |
| Clear | | For desk accessories. To erase the terminal display, use **Connect → Clear Screen**. |

### Connect menu

| Command | Shortcut | Purpose |
|---|---|---|
| Dial… | Command-Shift-D | Enter a number and call it. |
| Internet BBS… | Command-Shift-I | Call a board by host name and TCP port through a serial network modem. |
| Hang Up | Command-Shift-H | Pause, send `+++`, pause again, then send `ATH0` and Return. |
| Send Break | Command-Shift-B | Send a brief serial break. |
| Send Escape | Command-[ | Send one Escape character. |
| Clear Screen | | Erase the screen and return the cursor to the upper left. |
| Reset Terminal | | Clear the display and restore ordinary terminal operation. |

---

## Appendix B. Notes for the disk preparer

*This appendix is for the person preparing a disk for a vintage Macintosh today. If you already have a working application in the Finder, begin with Chapter 1.*

MacOnline! targets the 68000 processor, the original 64K ROM Macintosh Toolbox and a 512-by-342 black-and-white screen. The application has not yet been verified on an original 128K or 512K Macintosh. Check launch, available memory, the serial port and capture on a working copy before relying on it for a call.

### Preparing the application

On the build computer, install Python 3.6 or later, CMake 3.13 or later and the Retro68 68K toolchain with Macintosh Toolbox interfaces and a linker supporting `--mac-flat`. From the `maconline` directory, substitute your actual toolchain path:

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=/path/to/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake
cmake --build build
```

**Choose the right file.** The two files ending in `.bin` are different.

| Build output | How to use it |
|---|---|
| `MacOnline.bin` | MacBinary package. Decode with a MacBinary utility that preserves both forks and Finder information. Copy the resulting application, not the encoded file, to the working disk. |
| `MacOnline-400K.dsk` | Single-sided 400K MFS application disk for the original Macintosh 128K and 512K. Start with a separate System disk. |
| `MacOnline.dsk` | 800K HFS disk image for use with a compatible system or emulator. It is not a Macintosh startup disk. |
| `MacOnline.raw.bin` | Flat 68000 program image for a custom loader. It lacks the Finder packaging and interface resources. Renaming it won’t make it a Finder application. |

For a stock 128K or 512K with the original ROM, make a working copy of **MacOnline-400K.dsk** outside the build folder. The application and its resource fork are already on the disk. Use a compatible 400K disk drive or disk emulator; an ordinary USB floppy drive can’t write the original Macintosh 400K recording format.

Start the vintage Macintosh from a compatible System disk, then open the working copy. If testing in an emulator, make sure it actually supports serial input and output and that the emulated port is connected. A working screen alone doesn’t test the modem.

### Using a present-day serial modem substitute

Before handing the disk to another caller, check the following:

- **Serial connection.** The adapter or emulator bridge must understand a dial command followed by `host:port`. A serial cable or a raw network socket by itself doesn’t interpret modem commands.
- **Speed and format.** Set the adapter to a speed MacOnline! offers: 300, 1200, 2400, 4800, 9600 or 19200 bits per second. Start with 8-N-1. Match the settings at both ends.
- **Network.** The adapter supplies name lookup, TCP and Telnet negotiation. MacOnline! does not provide a native TCP/IP stack, SSH or a web browser.
- **Check the installation.** Try the [attention command](#a-rehearsal-without-a-telephone-call), then follow [Calling an Internet board](#calling-an-internet-board). An `OK` tests the serial link. A greeting from the board tests the whole connection.

---

### Using a Raspberry Pi as a Wi-Fi modem

Suppose you have a Raspberry Pi on your desk and no modem. With a suitable cable, a USB adapter and a little program called [tcpser](https://github.com/go4retro/tcpser), the Pi can take the modem’s place. Macintosh gives the Pi a dialing command. The Pi calls the board over Wi-Fi and passes the letters back and forth. You needn’t change anything on your Macintosh disk.

#### Choose the right cable

For an original Macintosh 128K or 512K, ask for these parts:

- A Wi-Fi-equipped Raspberry Pi running Raspberry Pi OS, with a power supply and a free USB host port.
- A Linux-compatible **USB-to-RS-232 adapter** with a standard PC serial connector (usually a nine-pin male plug).
- A **Macintosh 128K/512K to PC serial transfer cable**, wired as a **null modem** for the original Mac’s nine-pin RS-422 port and the PC’s RS-232 port. Ask for one that supports a three-wire connection without hardware handshaking.

**Mind the plugs.** The two nine-pin sockets aren’t wired alike. Don’t use an ordinary PC serial cable, a USB-to-TTL lead or the Pi’s bare GPIO pins. If you already have a Macintosh-to-RS-232 *modem* cable, you’ll need a matching RS-232 null-modem adapter between it and the USB adapter. Use only one crossover. A later Macintosh with a round eight-pin socket needs a cable made for that socket.

With both machines switched off, connect the parts in this order:

```text
Macintosh Modem port (telephone handset)
        |
Mac-to-PC serial transfer cable
        |
USB-to-RS-232 adapter
        |
Raspberry Pi USB port  )))  Wi-Fi  )))  Internet board
```

#### Make the Pi answer the telephone

1. Start the Pi. Use the network menu on its desktop to join your Wi-Fi network. Enter the network password **on the Pi**, not in MacOnline! Open a Web page on the Pi to make sure the connection works.
2. Open **Terminal** on the Pi. To find the adapter, type:

   ```sh
   ls -l /dev/serial/by-id/
   ```

   Look at the end of the line for a name such as `ttyUSB0`. In the following example the complete name is `/dev/ttyUSB0`. Substitute your own name if it differs.

3. The first time only, fetch and build the modem program. Give each line a Return. If a line reports an error, stop there before going on.

   ```sh
   sudo apt update
   sudo apt install git build-essential
   git clone https://github.com/go4retro/tcpser.git "$HOME/tcpser"
   make -C "$HOME/tcpser"
   ```

4. Each time you want to use the Pi as a modem, start the program in Terminal:

   ```sh
   "$HOME/tcpser/tcpser" -d /dev/ttyUSB0 -s 2400 -i '&K0' -p 127.0.0.1:6400
   ```

   The speed is 2400 bits per second. `&K0` requests no flow control. The last setting keeps the incoming listener on the Pi itself. **6400 isn’t the board’s number.** Leave this window open while you use Macintosh. There may be nothing to see until Macintosh speaks.

#### Try a call from Macintosh

1. Start Macintosh and open MacOnline! Choose **File → Settings…**. Click **Modem**, **2400** and **8-N-1**. Leave **XON/XOFF flow control** and **Local echo** unchecked.
2. Click **OK & Wi-Fi…**, then **Test Modem**. Look for `OK`. Click **Cancel** to return to the terminal. You’ve already arranged the Wi-Fi connection on the Pi, so **don’t click Start Setup** or send `AT+CONFIG`. You can also click **OK** in Settings and type `AT` followed by **Return** instead.
3. Choose **Connect → Internet BBS…**. Enter the board’s host name, its published Telnet port and `ATDT` for the dial command. Click **Dial**. Look for `CONNECT`, then the board’s greeting. For an illustrated example, see [Calling an Internet board](#calling-an-internet-board).
4. Sign off at the board and choose **Connect → Hang Up**. To put the modem away, press **Control-C** in the Pi’s Terminal window. Next time, start again at step 4 of the Pi instructions.

**If the Pi says “Permission denied”** when opening the serial port, type `sudo usermod -aG dialout "$USER"` on the Pi, then log out and back in. If the adapter has no entry under `/dev/serial/by-id/`, try `ls /dev/ttyUSB* /dev/ttyACM*` to find its name.

**If Macintosh gets no answer**, check the handset socket, the cable wiring and the speed at both ends. Make sure no other program on the Pi is using the adapter. **If you get `OK` but no greeting**, the serial link works. Check the Pi’s Wi-Fi connection and the board’s address and port. Remember that Telnet carries your typing in plain text. Use a password you don’t use elsewhere.

---

## Appendix C. A bulletin board directory

Make a copy of this page for each bulletin board. Keep it beside your Macintosh. Leave passwords out of the directory.

```text
  BULLETIN BOARD ________________________________________

  Telephone number ______________________________________

  Internet host _________________________________________

  TCP port ___________________  Dial prefix _____________

  Hours ______________________  Time zone _______________

  System operator _______________________________________

  Speed ______________________  Format __________________

  Terminal type ______________  Local echo ______________

  Modem setup ________________  Dial command ____________

  First question ________________________________________

  How to ask for help ___________________________________

  How to sign off _______________________________________

  Time limit _________________  Cost ____________________

  Notes _________________________________________________

  _______________________________________________________
```

---

## Quick reference card

```text
+------------------------------------------------------------------+
|  MacOnline!                                  KEEP BY THE MAC     |
+------------------------------------------------------------------+
|  BEFORE YOU CALL                                                 |
|  File: Settings...      Check port, speed and format.            |
|  Type AT, then Return.  Look for OK from the modem.              |
|  TELEPHONE: Connect > Dial...  Check the number. Click Dial.     |
|  INTERNET:  Connect > Internet BBS...                            |
|  Use a Wi-Fi modem or a serial bridge. Try 8-N-1.                |
|  BBS host: name or IPv4 only. TCP port: 23 or as listed.         |
|  Check the dial prefix (usually ATDT). Click Dial.               |
|  Wait for CONNECT.      Follow the board's instructions.         |
|                                                                  |
|  WHEN THE BOARD ASKS                                             |
|  Columns: 80            Lines: 24          VT100 or ANSI         |
|  Control-letter         Command-letter                           |
|  Escape                 Command-[                                |
|                                                                  |
|  WITH THE ORIGINAL KEYBOARD SETTINGS                             |
|  Telephone dial         Command-Shift-D                          |
|  Internet BBS           Command-Shift-I                          |
|  Receive File           Command-Shift-R                          |
|  Send File              Command-Shift-S                          |
|  Copy Screen            Command-Shift-C                          |
|  Paste to Host          Command-Shift-V                          |
|  Hang Up                Command-Shift-H                          |
|  Quit                   Command-Shift-Q                          |
|                                                                  |
|  TO KEEP A BULLETIN                                              |
|  File: Start Capture... before requesting the bulletin.          |
|  File: Stop Capture     after the last line.                     |
|                                                                  |
|  BEFORE YOU GO                                                   |
|  Sign off. Hang up. Check the line. Stop capture. Quit.          |
+------------------------------------------------------------------+
```

*The telephone is yours again.*
