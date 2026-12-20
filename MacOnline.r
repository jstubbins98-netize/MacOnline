/*
 * MacOnline.r - resources for MacOnline!
 *
 * Compiled with Rez (Retro68 includes a compatible Rez). Dialogs use the
 * fixed DLOG/ALRT positions, sized for the 512 x 342 screen
 * of the Macintosh 128K and 512K.
 */

#define SystemSevenOrLater 1

#include "Menus.r"
#include "Dialogs.r"
#include "Icons.r"
#include "Finder.r"

/* Same flags as Retro68APPL.r, with a smaller partition for MultiFinder.
   The original single-application Finder does not use SIZE. */
data 'SIZE' (-1) {
    $"0080 00020000 00010000"
};

/* ---------------------------------------------------------------- Menus */

resource 'MENU' (128) {
	128, textMenuProc, 0x7FFFFFFD, enabled, apple,
	{
		"About MacOnline!\0xC9", noIcon, noKey, noMark, plain;
		"-", noIcon, noKey, noMark, plain
	}
};

resource 'MENU' (129) {
	129, textMenuProc, 0x7FFFFF7D, enabled, "File",
	{
		"Settings\0xC9", noIcon, noKey, noMark, plain;
		"-", noIcon, noKey, noMark, plain;
		"Start Capture\0xC9", noIcon, noKey, noMark, plain;
		"Stop Capture", noIcon, noKey, noMark, plain;
        "Receive File\0xC9", noIcon, "R", noMark, plain;
        "Send File\0xC9", noIcon, "S", noMark, plain;
		"-", noIcon, noKey, noMark, plain;
		"Quit", noIcon, "Q", noMark, plain
	}
};

resource 'MENU' (130) {
	130, textMenuProc, 0x7FFFFFFD, enabled, "Edit",
	{
		"Undo", noIcon, "Z", noMark, plain;
		"-", noIcon, noKey, noMark, plain;
		"Cut", noIcon, "X", noMark, plain;
		"Copy Screen", noIcon, "C", noMark, plain;
		"Paste to Host", noIcon, "V", noMark, plain;
		"Clear", noIcon, noKey, noMark, plain
	}
};

resource 'MENU' (131) {
	131, textMenuProc, 0x7FFFFF6F, enabled, "Connect",
	{
		"Dial\0xC9", noIcon, "D", noMark, plain;
		"Hang Up", noIcon, "H", noMark, plain;
		"Send Break", noIcon, "B", noMark, plain;
		"Send Escape", noIcon, noKey, noMark, plain;
		"-", noIcon, noKey, noMark, plain;
		"Clear Screen", noIcon, noKey, noMark, plain;
		"Reset Terminal", noIcon, noKey, noMark, plain;
        "-", noIcon, noKey, noMark, plain;
        "Internet BBS\0xC9", noIcon, "I", noMark, plain
	}
};

/* ------------------------------------------------------ Settings dialog */

resource 'DLOG' (128) {
	{50, 91, 292, 421}, dBoxProc, invisible, noGoAway, 0x0, 128, "", noAutoCenter
};

resource 'DITL' (128) {
	{
		/* 1 */ {212, 240, 232, 310}, Button { enabled, "OK" },
		/* 2 */ {212, 150, 232, 220}, Button { enabled, "Cancel" },

		/* 3 */ {10, 10, 26, 64}, StaticText { disabled, "Port:" },
		/* 4 */ {10, 70, 26, 160}, RadioButton { enabled, "Modem" },
		/* 5 */ {10, 170, 26, 270}, RadioButton { enabled, "Printer" },

		/* 6 */ {36, 10, 52, 64}, StaticText { disabled, "Speed:" },
		/* 7 */ {36, 70, 52, 130}, RadioButton { enabled, "300" },
		/* 8 */ {36, 130, 52, 190}, RadioButton { enabled, "1200" },
		/* 9 */ {36, 190, 52, 250}, RadioButton { enabled, "2400" },
		/* 10 */ {56, 70, 72, 130}, RadioButton { enabled, "4800" },
		/* 11 */ {56, 130, 72, 190}, RadioButton { enabled, "9600" },
		/* 12 */ {56, 190, 72, 260}, RadioButton { enabled, "19200" },

		/* 13 */ {82, 10, 98, 64}, StaticText { disabled, "Format:" },
		/* 14 */ {82, 70, 98, 150}, RadioButton { enabled, "8-N-1" },
		/* 15 */ {82, 150, 98, 230}, RadioButton { enabled, "7-E-1" },

		/* 16 */ {106, 10, 122, 320}, CheckBox { enabled, "XON/XOFF flow control" },
		/* 17 */ {122, 10, 138, 320}, CheckBox { enabled, "Local echo" },
		/* 18 */ {138, 10, 154, 320}, CheckBox { enabled, "Command key acts as Control key" },
		/* 19 */ {154, 10, 170, 320}, CheckBox { enabled, "Backspace sends Delete" },
		/* 20 */ {170, 10, 186, 320}, CheckBox { enabled, "IBM PC (ANSI) graphics" },
		/* 21 */ {186, 10, 202, 320}, CheckBox { enabled, "Add line feed after carriage return" },
        /* 22 */ {212, 10, 232, 136}, Button { enabled, "OK & Wi-Fi\0xC9" }
	}
};

/* ---------------------------------------------------------- Dial dialog */

resource 'DLOG' (129) {
	{80, 106, 206, 406}, dBoxProc, invisible, noGoAway, 0x0, 129, "", noAutoCenter
};

resource 'DITL' (129) {
	{
		/* 1 */ {96, 220, 116, 290}, Button { enabled, "Dial" },
		/* 2 */ {96, 130, 116, 200}, Button { enabled, "Cancel" },
		/* 3 */ {12, 10, 28, 120}, StaticText { disabled, "Phone number:" },
		/* 4 */ {12, 125, 28, 290}, EditText { enabled, "" },
		/* 5 */ {40, 10, 56, 120}, StaticText { disabled, "Modem setup:" },
		/* 6 */ {40, 125, 56, 290}, EditText { enabled, "" },
		/* 7 */ {68, 10, 84, 120}, StaticText { disabled, "Dial command:" },
		/* 8 */ {68, 125, 84, 290}, EditText { enabled, "" }
	}
};

/* ---------------------------------------------------------------- About */

resource 'ALRT' (130) {
	{50, 66, 230, 446},
	130,
	{
		OK, visible, silent,
		OK, visible, silent,
		OK, visible, silent,
		OK, visible, silent
	}, noAutoCenter
};

resource 'DITL' (130) {
	{
		/* 1 */ {146, 296, 166, 366}, Button { enabled, "OK" },
		/* 2 */ {12, 16, 138, 366}, StaticText { disabled,
			"MacOnline! 1.1\0x0D"
			"A BBS terminal for the Macintosh 128K and 512K.\0x0D\0x0D"
			"VT100/ANSI, Hayes dialing, XMODEM "
			"and text capture.\0x0D\0x0D"
			"Command-key combinations send Control codes "
			"(Command-[ is Esc). Hold Shift as well to use menu shortcuts."
		}
	}
};

/* ---------------------------------------------------------------- Error */

resource 'ALRT' (131) {
	{80, 96, 200, 416},
	131,
	{
		OK, visible, sound1,
		OK, visible, sound1,
		OK, visible, sound1,
		OK, visible, sound1
	}, noAutoCenter
};

resource 'DITL' (131) {
	{
		/* 1 */ {86, 230, 106, 300}, Button { enabled, "OK" },
		/* 2 */ {10, 64, 78, 310}, StaticText { disabled, "^0" }
	}
};

/* ------------------------------------------------------- Finder support */

type 'MOnl' {
	pstring;
};

resource 'MOnl' (0, "Owner resource") {
	"MacOnline! 1.1"
};

resource 'FREF' (128) {
	'APPL', 0, ""
};

resource 'BNDL' (128) {
	'MOnl', 0,
	{
		'ICN#', { 0, 128 },
		'FREF', { 0, 128 }
	}
};

/* Generated by tools/make_icon.js: globe and Macintosh mouse */
resource 'ICN#' (128) {
	{
		$"00000000 001FC000 00727000 01A22C00"
		$"02222200 04421100 087FF080 0BC21EFC"
		$"1C8209C2 108208A1 20820921 20820221"
		$"20820C21 7FFF11E1 A0806022 A0818824"
		$"A0860838 901808B0 40E20FFC 3F020802"
		$"087FEBFB 04420A0B 02222BFB 01A22803"
		$"00727803 001FC803 00000803 00000803"
		$"00000803 00000803 000007FE 000003FC",

		$"00000000 001FC000 007FF000 01FFFC00"
		$"03FFFE00 07FFFF00 0FFFFF80 0FFFFFFC"
		$"1FFFFFC2 1FFFFFE1 3FFFFFE1 3FFFFFE1"
		$"3FFFFFE1 7FFFFFE1 BFFFFFE2 BFFFFFE4"
		$"BFFFFFF8 9FFFFFF0 5FFFFFFC 3FFFFFFE"
		$"0FFFFFFF 07FFFFFF 03FFFFFF 01FFFFFF"
		$"007FFFFF 001FCFFF 00000FFF 00000FFF"
		$"00000FFF 00000FFF 000007FE 000003FC"
	}
};

/* Internet dialing via a Hayes-compatible serial network modem. */
resource 'DLOG' (132) {
    {69, 52, 267, 460}, dBoxProc, invisible, noGoAway, 0, 132, "", noAutoCenter
};
resource 'DITL' (132) {
    {
        {164, 320, 184, 394}, Button { enabled, "Dial" },
        {164, 230, 184, 304}, Button { enabled, "Cancel" },
        {42, 14, 58, 116}, StaticText { disabled, "BBS host:" },
        {42, 125, 58, 392}, EditText { enabled, "" },
        {72, 14, 88, 116}, StaticText { disabled, "TCP port:" },
        {72, 125, 88, 190}, EditText { enabled, "" },
        {102, 14, 118, 122}, StaticText { disabled, "Dial command:" },
        {102, 125, 118, 392}, EditText { enabled, "" },
        {12, 14, 30, 396}, StaticText { disabled, "Internet BBS via Wi-Fi modem or serial bridge" },
        {72, 202, 90, 396}, StaticText { disabled, "Telnet usually uses 23." },
        {132, 14, 152, 398}, StaticText { disabled, "Example: ATDTbbs.example.org:2323" }
    }
};

resource 'DLOG' (133) {
    {60, 42, 282, 470}, dBoxProc, invisible, noGoAway, 0, 133, "", noAutoCenter
};
resource 'DITL' (133) {
    {
        {186, 302, 206, 412}, Button { enabled, "Start Setup" },
        {186, 206, 206, 286}, Button { enabled, "Cancel" },
        {186, 16, 206, 134}, Button { enabled, "Test Modem" },
        {12, 16, 30, 414}, StaticText { disabled, "Serial Wi-Fi Modem" },
        {38, 16, 76, 414}, StaticText { disabled, "Hang up first. Test Modem sends AT. For setup, use the menu command from your modem handbook." },
        {84, 16, 102, 144}, StaticText { disabled, "Setup command:" },
        {84, 150, 102, 410}, EditText { enabled, "AT+CONFIG" },
        {114, 16, 152, 414}, StaticText { disabled, "Follow the modem's prompts in the terminal. Do not put your password in the command box." },
        {156, 16, 176, 414}, StaticText { disabled, "Ready to test the serial connection." }
    }
};

resource 'DLOG' (134) {
    {78, 52, 258, 460}, dBoxProc, invisible, noGoAway, 0, 134, "", noAutoCenter
};
resource 'DITL' (134) {
    {
        {144, 286, 164, 392}, Button { enabled, "Save As..." },
        {144, 192, 164, 268}, Button { enabled, "Cancel" },
        {12, 16, 32, 396}, StaticText { disabled, "Receive File - XMODEM or XMODEM-1K" },
        {44, 16, 62, 226}, StaticText { disabled, "Original size in bytes:" },
        {44, 236, 62, 390}, EditText { enabled, "" },
        {74, 16, 112, 394}, StaticText { disabled, "Leave blank to keep the entire last block, including any padding. Choose a new file name." },
        {114, 16, 134, 394}, StaticText { disabled, "Command-period cancels a transfer." }
    }
};
