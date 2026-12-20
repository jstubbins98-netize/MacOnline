/*
 * MacOnline! 1.1
 * A BBS terminal program for the Macintosh 128K and Macintosh 512K.
 *
 * - 80 x 24 VT100 / ANSI-BBS emulation in 9-point Monaco
 * - IBM PC box-drawing and block graphics drawn with QuickDraw
 * - Modem or printer port, 300 to 19200 bps, 8-N-1 or 7-E-1, XON/XOFF
 * - Hayes-compatible dialing and hang-up
 * - Capture incoming text to a file; copy the screen; paste to the host
 * - Desk accessories supported
 *
 * Written for the 64K ROM Toolbox (Inside Macintosh I-III): no
 * WaitNextEvent, no Color QuickDraw, no hierarchical menus, no HFS-only
 * calls. Runs in the ~100K application heap of a 128K Mac.
 *
 * main.c holds the user interface: event loop, menus, window, dialogs and
 * screen drawing. The emulator itself is in term.c.
 */
#include "compat.h"
#include "term.h"
#include "settings.h"
#include "serial.h"
#include "capture.h"
#include "receive.h"
#include "send.h"
#include "wifi.h"

/* ------------------------------------------------------------------------
   Resource IDs (see MacOnline.r)
   ------------------------------------------------------------------------ */
enum { mApple = 128, mFile = 129, mEdit = 130, mConnect = 131 };

enum { iAbout = 1 };
enum { iSettings = 1, iStartCapture = 3, iStopCapture = 4, iReceive = 5, iSendFile = 6, iQuit = 8 };
enum { iUndo = 1, iCut = 3, iCopy = 4, iPaste = 5, iClear = 6 };
enum { iDial = 1, iHangUp = 2, iBreak = 3, iSendEsc = 4,
       iClearScreen = 6, iResetTerm = 7, iInternet = 9 };

enum { kSettingsDlg = 128, kDialDlg = 129, kInternetDlg = 132, kAboutAlrt = 130, kErrorAlrt = 131 };

/* Settings dialog items */
enum {
    sOK = 1, sCancel = 2,
    sPortModem = 4, sPortPrinter = 5,
    sBaudFirst = 7,                 /* 7..12 = 300 .. 19200 */
    s8N1 = 14, s7E1 = 15,
    sXonXoff = 16, sEcho = 17, sCmdCtrl = 18, sBsDel = 19,
    sPcGfx = 20, sAutoLF = 21, sWifi = 22
};

/* Dial dialog items */
enum { dDial = 1, dCancel = 2, dPhone = 4, dInit = 6, dDialCmd = 8 };

/* ------------------------------------------------------------------------
   Layout
   ------------------------------------------------------------------------ */
#define kMonaco      4
#define kFontSize    9
#define kMargin      4
#define kStatusH     14
#define kBlinkTicks  30

/* ------------------------------------------------------------------------
   Globals
   ------------------------------------------------------------------------ */
static Term       gTerm;
static Settings   gSet;
static WindowPtr  gWin;
static MenuHandle gAppleMenu, gFileMenu, gEditMenu, gConnMenu;
static short      gAppVol;

static short gCellW = 6, gCellH = 11, gAscent = 9;
static Rect  gTermRect, gStatusRect;

static Boolean gQuit = false;
static Boolean gActive = true;
static Boolean gCursorDrawn = false;
static Rect    gCursorRect;
static Boolean gCursorPhase = true;
static unsigned long gBlinkTick = 0;
static Boolean gSending;
static long gTransferBytes = -1;
static Boolean gStatusDirty = true;

static void render(void);

/* ------------------------------------------------------------------------
   Pascal string helpers
   ------------------------------------------------------------------------ */
static void pset(unsigned char *d, const unsigned char *s)
{
    short i;
    for (i = 0; i <= s[0]; i++) d[i] = s[i];
}

static void pcat(unsigned char *d, const unsigned char *s)
{
    short i;
    for (i = 1; i <= s[0] && d[0] < 255; i++) d[++d[0]] = s[i];
}

static void pcatc(unsigned char *d, const char *s)
{
    while (*s && d[0] < 255) d[++d[0]] = (unsigned char)*s++;
}

static void pcatnum(unsigned char *d, long n)
{
    char tmp[12];
    short i = 0;
    if (n < 0) { pcatc(d, "-"); n = -n; }
    do { tmp[i++] = (char)('0' + n % 10); n /= 10; } while (n > 0 && i < 11);
    while (i > 0 && d[0] < 255) d[++d[0]] = (unsigned char)tmp[--i];
}

static void pcopymax(unsigned char *d, const unsigned char *s, short max)
{
    short i, n = s[0];
    if (n > max) n = max;
    d[0] = (unsigned char)n;
    for (i = 1; i <= n; i++) d[i] = s[i];
}

/* ------------------------------------------------------------------------
   Alerts
   ------------------------------------------------------------------------ */
static void alert_text(const unsigned char *msg)
{
    ParamText(msg, (const unsigned char *)"\p", (const unsigned char *)"\p", (const unsigned char *)"\p");
    InitCursor();
    StopAlert(kErrorAlrt, nil);
}

static void alert_err(const char *what, OSErr err)
{
    Str255 s;
    s[0] = 0;
    pcatc(s, what);
    if (err != noErr) {
        pcatc(s, " (error ");
        pcatnum(s, err);
        pcatc(s, ")");
    }
    alert_text(s);
}

/* ------------------------------------------------------------------------
   Serial <-> terminal glue
   ------------------------------------------------------------------------ */
static void term_reply_cb(void *ctx, const unsigned char *data, short len)
{
    (void)ctx;
    serial_write(data, len);
}

static void term_text_cb(void *ctx, unsigned char c)
{
    (void)ctx;
    capture_putc(c);
}

static void send_bytes(const unsigned char *b, long n)
{
    serial_write(b, n);
    if (gSet.localEcho) term_feed(&gTerm, b, n);
    gCursorPhase = true;
    gBlinkTick = TickCount();
}

static void send_byte(unsigned char c)
{
    send_bytes(&c, 1);
}

static void send_pstr(const unsigned char *p)
{
    send_bytes(p + 1, p[0]);
}

static void poll_serial(void)
{
    static unsigned char buf[256];
    long n;
    short loops = 0;

    /* Drain up to 2K per pass so 9600 bps keeps up, then let the screen
       catch up. */
    while (loops++ < 8 && (n = serial_read(buf, sizeof buf)) > 0) {
        term_feed(&gTerm, buf, n);
        gCursorPhase = true;
        gBlinkTick = TickCount();
    }
    if (gTerm.bells) {
        SysBeep(5);
        gTerm.bells = 0;
    }
}

/* Wait while still showing incoming characters (used by dial / hang up). */
static void pause_polling(long ticks)
{
    unsigned long until = TickCount() + ticks;
    while (TickCount() < until) {
        SystemTask();
        poll_serial();
        render();
    }
}

static void apply_term_settings(void)
{
    gTerm.pcGraphics = gSet.pcGraphics ? 1 : 0;
    gTerm.autoLF = gSet.autoLF ? 1 : 0;
}

static void open_port(void)
{
    OSErr err = serial_open(&gSet);
    gStatusDirty = true;
    if (err != noErr) {
        alert_err(gSet.port == kPortPrinter
                      ? "The printer port could not be opened. AppleTalk may be using it."
                      : "The modem port could not be opened.",
                  err);
    }
}

/* ------------------------------------------------------------------------
   Drawing
   ------------------------------------------------------------------------ */
static void cell_rect(short r, short c0, short c1, Rect *rr)
{
    rr->top    = gTermRect.top + r * gCellH;
    rr->bottom = rr->top + gCellH;
    rr->left   = gTermRect.left + c0 * gCellW;
    rr->right  = gTermRect.left + c1 * gCellW;
}

/* IBM PC box drawing and block characters, drawn with QuickDraw. */
static void draw_gfx(short r, short c, unsigned char code, unsigned char attr)
{
    Rect cell, b;
    short cx, cy, x0, x1, y0, y1;

    cell_rect(r, c, c + 1, &cell);
    EraseRect(&cell);
    b = cell;

    if (code >= GFX_BLOCKS) {
        switch (code) {
        case GFX_SHADE_LIGHT: FillRect(&b, &QD(ltGray)); break;
        case GFX_SHADE_MED:   FillRect(&b, &QD(gray));   break;
        case GFX_SHADE_DARK:  FillRect(&b, &QD(dkGray)); break;
        case GFX_FULL:        PaintRect(&b); break;
        case GFX_LOWER_HALF:  b.top = cell.top + gCellH / 2;       PaintRect(&b); break;
        case GFX_UPPER_HALF:  b.bottom = cell.top + gCellH / 2;    PaintRect(&b); break;
        case GFX_LEFT_HALF:   b.right = cell.left + gCellW / 2;    PaintRect(&b); break;
        case GFX_RIGHT_HALF:  b.left = cell.left + gCellW / 2;     PaintRect(&b); break;
        case GFX_SMALL_SQ:    InsetRect(&b, 1, gCellH / 4);        PaintRect(&b); break;
        }
    } else {
        cx = cell.left + gCellW / 2 - 1;
        cy = cell.top + gCellH / 2;
        x0 = cell.left;  x1 = cell.right - 1;
        y0 = cell.top;   y1 = cell.bottom - 1;
        PenNormal();

        if (code & GFX_DOUBLE) {
            if (code & GFX_UP)    { MoveTo(cx - 1, y0); LineTo(cx - 1, cy + 1);
                                    MoveTo(cx + 1, y0); LineTo(cx + 1, cy + 1); }
            if (code & GFX_DOWN)  { MoveTo(cx - 1, cy - 1); LineTo(cx - 1, y1);
                                    MoveTo(cx + 1, cy - 1); LineTo(cx + 1, y1); }
            if (code & GFX_LEFT)  { MoveTo(x0, cy - 1); LineTo(cx + 1, cy - 1);
                                    MoveTo(x0, cy + 1); LineTo(cx + 1, cy + 1); }
            if (code & GFX_RIGHT) { MoveTo(cx - 1, cy - 1); LineTo(x1, cy - 1);
                                    MoveTo(cx - 1, cy + 1); LineTo(x1, cy + 1); }
        } else {
            if (code & GFX_UP)    { MoveTo(cx, y0); LineTo(cx, cy); }
            if (code & GFX_DOWN)  { MoveTo(cx, cy); LineTo(cx, y1); }
            if (code & GFX_LEFT)  { MoveTo(x0, cy); LineTo(cx, cy); }
            if (code & GFX_RIGHT) { MoveTo(cx, cy); LineTo(x1, cy); }
        }
    }

    if (attr & ATTR_INVERSE) InvertRect(&cell);
}

static void draw_row(short r)
{
    short c = 0, s, x, y;
    unsigned char a;
    Rect rr;

    while (c < TERM_COLS) {
        a = gTerm.at[r][c];
        if (a & ATTR_GFX) {
            draw_gfx(r, c, gTerm.ch[r][c], a);
            c++;
            continue;
        }

        /* A run of cells with identical attributes is drawn in one call */
        s = c;
        while (c < TERM_COLS && gTerm.at[r][c] == a) c++;
        cell_rect(r, s, c, &rr);
        x = rr.left;
        y = rr.top + gAscent;

        if (a & ATTR_INVERSE) {
            PaintRect(&rr);
            TextMode(srcBic);
        } else {
            EraseRect(&rr);
            TextMode(srcOr);
        }

        MoveTo(x, y);
        DrawText((Ptr)gTerm.ch[r], s, c - s);

        if (a & ATTR_BOLD) {        /* overstrike one pixel right */
            MoveTo(x + 1, y);
            DrawText((Ptr)gTerm.ch[r], s, c - s);
        }
        if (a & ATTR_UNDER) {
            PenNormal();
            if (a & ATTR_INVERSE) PenMode(patBic);
            MoveTo(x, y + 1);
            LineTo(rr.right - 1, y + 1);
            PenNormal();
        }
    }
    TextMode(srcOr);
}

static void draw_status(void)
{
    Str255 s;
    Rect r = gStatusRect;

    EraseRect(&r);
    PenNormal();
    MoveTo(r.left, r.top);
    LineTo(r.right - 1, r.top);

    s[0] = 0;
    if (!serial_is_open()) {
        pcatc(s, "Port closed");
    } else {
        pcatc(s, gSet.port == kPortPrinter ? "Printer port " : "Modem port ");
        pcat(s, settings_baud_name(gSet.baud));
        pcatc(s, gSet.format == kFormat7E1 ? " 7-E-1" : " 8-N-1");
        if (gSet.xonxoff) pcatc(s, "  XON/XOFF");
    }
    if (gSet.localEcho) pcatc(s, "  Echo");
    if (gSet.pcGraphics) pcatc(s, "  ANSI");
    if (capture_active()) {
        pcatc(s, "  Capturing: ");
        pcat(s, capture_name());
    }

    if (gTransferBytes >= 0) {
        s[0]=0;
        if (gSending && !gTransferBytes) pcatc(s,"Waiting: choose Receive File in companion");
        else {
            pcatc(s,"XMODEM: "); pcatnum(s,gTransferBytes);
            pcatc(s,gSending ? " bytes sent" : " bytes received");
        }
        pcatc(s,"   Command-period cancels");
    }
    MoveTo(gTermRect.left, r.top + 2 + gAscent);
    DrawString(s);
    gStatusDirty = false;
}

static void cursor_hide(void)
{
    if (gCursorDrawn) {
        InvertRect(&gCursorRect);
        gCursorDrawn = false;
    }
}

static void cursor_show(void)
{
    if (gActive && gTerm.cursorVisible && gCursorPhase && !gCursorDrawn) {
        cell_rect(gTerm.row, gTerm.col, gTerm.col + 1, &gCursorRect);
        InvertRect(&gCursorRect);
        gCursorDrawn = true;
    }
}

static Boolean can_blit(void)
{
    /* ScrollRect only moves what is visible. If a desk accessory covers
       part of the window or an update is pending, redraw instead. */
    if (FrontWindow() != gWin) return false;
    if (!EmptyRgn(((WindowPeek)gWin)->updateRgn)) return false;
    return true;
}

static void draw_dirty(void)
{
    short r;

    if (gTerm.scrolled > 0) {
        if (gTerm.scrolled < TERM_ROWS && can_blit()) {
            RgnHandle junk = NewRgn();
            ScrollRect(&gTermRect, 0, (short)(-gTerm.scrolled * gCellH), junk);
            DisposeRgn(junk);
            gTerm.scrolled = 0;
        } else {
            term_mark_all_dirty(&gTerm);
        }
    }
    for (r = 0; r < TERM_ROWS; r++) {
        if (gTerm.dirty[r]) {
            draw_row(r);
            gTerm.dirty[r] = 0;
        }
    }
    if (gStatusDirty) draw_status();
}

static void render(void)
{
    GrafPtr save;
    GetPort(&save);
    SetPort((GrafPtr)gWin);
    cursor_hide();
    draw_dirty();
    cursor_show();
    SetPort(save);
}

static Boolean needs_render(void)
{
    short r;
    if (gTerm.scrolled || gStatusDirty) return true;
    for (r = 0; r < TERM_ROWS; r++) if (gTerm.dirty[r]) return true;
    if (gCursorDrawn != (gActive && gTerm.cursorVisible && gCursorPhase)) return true;
    if (gCursorDrawn) {
        Rect cr;
        cell_rect(gTerm.row, gTerm.col, gTerm.col + 1, &cr);
        if (cr.left != gCursorRect.left || cr.top != gCursorRect.top) return true;
    }
    return false;
}

static void do_update(void)
{
    GrafPtr save;

    render();                   /* flush anything pending first */

    GetPort(&save);
    SetPort((GrafPtr)gWin);
    cursor_hide();
    BeginUpdate(gWin);
    term_mark_all_dirty(&gTerm);
    gStatusDirty = true;
    draw_dirty();
    EndUpdate(gWin);
    cursor_show();
    SetPort(save);
}

/* ------------------------------------------------------------------------
   Window and menus
   ------------------------------------------------------------------------ */
static void setup_window(void)
{
    Rect r, screen;
    FontInfo fi;
    short w, h, left, top;

    screen = QD(screenBits).bounds;
    SetRect(&r, 8, 40, 500, 330);
    gWin = NewWindow(nil, &r, (const unsigned char *)"\pMacOnline!", false, noGrowDocProc,
                     (WindowPtr)-1L, false, 0);
    SetPort((GrafPtr)gWin);
    TextFont(kMonaco);
    TextSize(kFontSize);
    GetFontInfo(&fi);
    gCellW = CharWidth('M');
    gCellH = fi.ascent + fi.descent + fi.leading;
    gAscent = fi.ascent;

    w = TERM_COLS * gCellW + 2 * kMargin;
    h = TERM_ROWS * gCellH + 2 * kMargin + kStatusH;

    left = (short)((screen.right - screen.left - w) / 2);
    if (left < 2) left = 2;
    top = 40;                               /* 20 menu bar + 18 title bar */
    if (top + h > screen.bottom - 2) top = screen.bottom - 2 - h;
    if (top < 38) top = 38;

    MoveWindow(gWin, left, top, false);
    SizeWindow(gWin, w, h, false);

    SetRect(&gTermRect, kMargin, kMargin,
            kMargin + TERM_COLS * gCellW, kMargin + TERM_ROWS * gCellH);
    SetRect(&gStatusRect, 0, gTermRect.bottom + kMargin, w, h);

    ShowWindow(gWin);
}

static void setup_menus(void)
{
    gAppleMenu = GetMenu(mApple);
    AppendResMenu(gAppleMenu, 'DRVR');
    gFileMenu = GetMenu(mFile);
    gEditMenu = GetMenu(mEdit);
    gConnMenu = GetMenu(mConnect);

    InsertMenu(gAppleMenu, 0);
    InsertMenu(gFileMenu, 0);
    InsertMenu(gEditMenu, 0);
    InsertMenu(gConnMenu, 0);
    DrawMenuBar();
}

static Boolean da_is_front(void)
{
    WindowPtr w = FrontWindow();
    return w != nil && ((WindowPeek)w)->windowKind < 0;
}

static void enable(MenuHandle m, short item, Boolean on)
{
    if (on) EnableItem(m, item);
    else    DisableItem(m, item);
}

static void adjust_menus(void)
{
    Boolean da = da_is_front();
    Boolean open = serial_is_open();

    enable(gFileMenu, iStartCapture, !capture_active());
    enable(gFileMenu, iStopCapture, capture_active());
    enable(gFileMenu, iSendFile, open && !capture_active());
    enable(gFileMenu, iReceive, open && !capture_active());

    enable(gEditMenu, iUndo, da);
    enable(gEditMenu, iCut, da);
    enable(gEditMenu, iClear, da);
    enable(gEditMenu, iCopy, true);         /* ours: copy the screen */
    enable(gEditMenu, iPaste, da || open);  /* ours: type the clipboard */

    enable(gConnMenu, iDial, open);
    enable(gConnMenu, iInternet, open);
    enable(gConnMenu, iHangUp, open);
    enable(gConnMenu, iBreak, open);
    enable(gConnMenu, iSendEsc, open);
}

/* ------------------------------------------------------------------------
   Clipboard
   ------------------------------------------------------------------------ */
static void copy_screen(void)
{
    Handle h;
    unsigned char *p;
    long len = 0, lastNonBlank = 0;
    short r, c, last;

    h = NewHandle((long)TERM_ROWS * (TERM_COLS + 1));
    if (h == nil) { SysBeep(10); return; }
    HLock(h);
    p = (unsigned char *)*h;

    for (r = 0; r < TERM_ROWS; r++) {
        last = TERM_COLS - 1;
        while (last >= 0 && term_cell_text(&gTerm, r, last) == ' ') last--;
        for (c = 0; c <= last; c++) p[len++] = term_cell_text(&gTerm, r, c);
        if (last >= 0) lastNonBlank = len;
        p[len++] = '\r';
    }
    len = lastNonBlank;                     /* drop trailing blank lines */

    ZeroScrap();
    PutScrap(len, 'TEXT', (Ptr)p);
    HUnlock(h);
    DisposeHandle(h);
}

static void paste_to_host(void)
{
    Handle h = NewHandle(0);
    long offset, len, i, chunk;

    if (h == nil) { SysBeep(10); return; }
    len = GetScrap(h, 'TEXT', &offset);
    if (len < 0) {
        if (len == memFullErr) alert_err("There is not enough memory to paste that much text.", 0);
        DisposeHandle(h);
        return;
    }
    if (len > 0 && serial_is_open()) {
        HLock(h);
        for (i = 0; i < len; i += chunk) {
            chunk = len - i;
            if (chunk > 32) chunk = 32;
            send_bytes((unsigned char *)*h + i, chunk);
            poll_serial();          /* keep reading so nothing overflows */
            render();
        }
        HUnlock(h);
    }
    DisposeHandle(h);
}

/* ------------------------------------------------------------------------
   Dialogs
   ------------------------------------------------------------------------ */
static Handle item_handle(DialogPtr d, short item)
{
    short type;
    Handle h;
    Rect box;
    GetDialogItem(d, item, &type, &h, &box);
    return h;
}

static void set_ctl(DialogPtr d, short item, short value)
{
    SetControlValue((ControlHandle)item_handle(d, item), value);
}

static short get_ctl(DialogPtr d, short item)
{
    return GetControlValue((ControlHandle)item_handle(d, item));
}

/* System 1-6 do not draw the heavy outline around the default button. */
static void outline_default(DialogPtr d)
{
    short type;
    Handle h;
    Rect box;
    GrafPtr save;

    GetPort(&save);
    SetPort((GrafPtr)d);
    GetDialogItem(d, 1, &type, &h, &box);
    PenSize(3, 3);
    InsetRect(&box, -4, -4);
    FrameRoundRect(&box, 16, 16);
    PenNormal();
    SetPort(save);
}

static void show_dialog(DialogPtr d)
{
    ShowWindow((WindowPtr)d);
    SelectWindow((WindowPtr)d);
    SetPort((GrafPtr)d);
    DrawDialog(d);
    outline_default(d);
    InitCursor();
}

static const char *test_modem(void)
{
    WifiReply reply = {{0}, 0};
    unsigned char buf[64];
    unsigned long start;
    long n, i;
    int result;
    if (serial_write((const unsigned char *)"AT\r", 3) != noErr)
        return "Cannot send AT. Check the serial port.";
    start = TickCount();
    do {
        SystemTask();
        n = serial_read(buf, sizeof buf);
        for (i = 0; i < n; ++i) {
            result = wifi_reply(&reply, buf[i]);
            if (result > 0) return "Modem answered OK. Serial link works.";
            if (result < 0) return "Modem answered ERROR. Check command mode.";
        }
    } while ((unsigned long)TickCount() - start < 180);
    return "No OK reply. Check port, cable and speed.";
}

static void do_wifi_dialog(void)
{
    DialogPtr d;
    Str255 cmd, status;
    short item;
    if (!serial_is_open()) return;
    if (capture_active() || gSet.localEcho) {
        alert_err("Stop capture and turn off Local echo before Wi-Fi setup.", 0);
        return;
    }
    d = GetNewDialog(133, nil, (WindowPtr)-1L);
    if (!d) { SysBeep(10); return; }
    SelectDialogItemText(d, 7, 0, 32767);
    show_dialog(d);
    for (;;) {
        ModalDialog(nil, &item);
        if (item == 2) break;
        status[0] = 0;
        if (item == 3) {
            pcatc(status, test_modem());
        } else if (item == 1) {
            GetDialogItemText(item_handle(d, 7), cmd);
            if (!wifi_prepare(cmd))
                pcatc(status, "Use one AT command, 2 to 63 ASCII characters.");
            else if (serial_write(cmd + 1, cmd[0]) != noErr)
                pcatc(status, "Could not send setup command. Check port.");
            else break;
        } else continue;
        SetPort((GrafPtr)d);
        SetDialogItemText(item_handle(d, 9), status);
    }
    DisposeDialog(d);
    SetPort((GrafPtr)gWin);
    render();
}

static void do_settings_dialog(void)
{
    DialogPtr d;
    short item, i;
    short port = gSet.port, baud = gSet.baud, format = gSet.format;
    Settings old = gSet;

    d = GetNewDialog(kSettingsDlg, nil, (WindowPtr)-1L);
    if (d == nil) { SysBeep(10); return; }

    set_ctl(d, sPortModem, port == kPortModem);
    set_ctl(d, sPortPrinter, port == kPortPrinter);
    for (i = 0; i < kBaudCount; i++) set_ctl(d, sBaudFirst + i, baud == i);
    set_ctl(d, s8N1, format == kFormat8N1);
    set_ctl(d, s7E1, format == kFormat7E1);
    set_ctl(d, sXonXoff, gSet.xonxoff);
    set_ctl(d, sEcho, gSet.localEcho);
    set_ctl(d, sCmdCtrl, gSet.cmdIsCtrl);
    set_ctl(d, sBsDel, gSet.bsIsDel);
    set_ctl(d, sPcGfx, gSet.pcGraphics);
    set_ctl(d, sAutoLF, gSet.autoLF);

    show_dialog(d);

    do {
        ModalDialog(nil, &item);
        if (item == sPortModem || item == sPortPrinter) {
            port = (item == sPortModem) ? kPortModem : kPortPrinter;
            set_ctl(d, sPortModem, port == kPortModem);
            set_ctl(d, sPortPrinter, port == kPortPrinter);
        } else if (item >= sBaudFirst && item < sBaudFirst + kBaudCount) {
            baud = item - sBaudFirst;
            for (i = 0; i < kBaudCount; i++) set_ctl(d, sBaudFirst + i, baud == i);
        } else if (item == s8N1 || item == s7E1) {
            format = (item == s8N1) ? kFormat8N1 : kFormat7E1;
            set_ctl(d, s8N1, format == kFormat8N1);
            set_ctl(d, s7E1, format == kFormat7E1);
        } else if (item >= sXonXoff && item <= sAutoLF) {
            set_ctl(d, item, !get_ctl(d, item));
        }
    } while (item != sOK && item != sWifi && item != sCancel);

    if (item == sOK || item == sWifi) {
        gSet.port = port;
        gSet.baud = baud;
        gSet.format = format;
        gSet.xonxoff    = get_ctl(d, sXonXoff) != 0;
        gSet.localEcho  = get_ctl(d, sEcho) != 0;
        gSet.cmdIsCtrl  = get_ctl(d, sCmdCtrl) != 0;
        gSet.bsIsDel    = get_ctl(d, sBsDel) != 0;
        gSet.pcGraphics = get_ctl(d, sPcGfx) != 0;
        gSet.autoLF     = get_ctl(d, sAutoLF) != 0;
    }
    DisposeDialog(d);
    SetPort((GrafPtr)gWin);

    if (item == sOK || item == sWifi) {
        apply_term_settings();
        if (gSet.port != old.port || gSet.baud != old.baud ||
            gSet.format != old.format || gSet.xonxoff != old.xonxoff ||
            !serial_is_open())
            open_port();
        settings_save(&gSet, gAppVol);
        gStatusDirty = true;
        if (item == sWifi) do_wifi_dialog();
    }
}

static void get_item_text(DialogPtr d, short item, unsigned char *dst, short max)
{
    Str255 s;
    GetDialogItemText(item_handle(d, item), s);
    pcopymax(dst, s, max);
}

static void do_dial(void)
{
    DialogPtr d;
    short item;
    Str255 cmd;

    d = GetNewDialog(kDialDlg, nil, (WindowPtr)-1L);
    if (d == nil) { SysBeep(10); return; }

    SetDialogItemText(item_handle(d, dPhone), gSet.phone);
    SetDialogItemText(item_handle(d, dInit), gSet.initStr);
    SetDialogItemText(item_handle(d, dDialCmd), gSet.dialCmd);
    SelectDialogItemText(d, dPhone, 0, 32767);

    show_dialog(d);
    do {
        ModalDialog(nil, &item);
    } while (item != dDial && item != dCancel);

    if (item == dDial) {
        get_item_text(d, dPhone, gSet.phone, 63);
        get_item_text(d, dInit, gSet.initStr, 63);
        get_item_text(d, dDialCmd, gSet.dialCmd, 31);
    }
    DisposeDialog(d);
    SetPort((GrafPtr)gWin);
    if (item != dDial) return;

    settings_save(&gSet, gAppVol);
    render();

    if (gSet.phone[0] == 0) {
        alert_err("Please enter a phone number to dial.", 0);
        return;
    }

    if (gSet.initStr[0] > 0) {
        send_pstr(gSet.initStr);
        send_byte('\r');
        pause_polling(90);          /* let the modem answer OK */
    }
    pset(cmd, gSet.dialCmd);
    pcat(cmd, gSet.phone);
    pcatc(cmd, "\r");
    send_pstr(cmd);
}

/* Reuse the field positions of the telephone dialog, not its settings. */
static void do_internet(void)
{
    DialogPtr d = GetNewDialog(kInternetDlg, nil, (WindowPtr)-1L);
    InternetDial next = gSet.internet;
    unsigned char *fields[] = { next.host, next.port, next.prefix };
    static const short limits[] = { 127, 5, 31 };
    Str255 cmd, text;
    short item, i;
    const char *error;
    OSErr err;
    if (d == nil) { SysBeep(10); return; }
    for (i = 0; i < 3; ++i)
        SetDialogItemText(item_handle(d, 4 + i * 2), fields[i]);
    SelectDialogItemText(d, 4, 0, 32767);
    show_dialog(d);
    for (;;) {
        ModalDialog(nil, &item);
        if (item == dCancel) break;
        if (item != dDial) continue;
        for (i = 0; i < 3; ++i) {
            GetDialogItemText(item_handle(d, 4 + i * 2), text);
            if (text[0] > limits[i]) break;
            pset(fields[i], text);
        }
        error = i < 3 ? "Use at most 127 host, 5 port and 31 command characters."
                      : internet_command(&next, cmd);
        if (!error) break;
        alert_err(error, 0);
        SetPort((GrafPtr)d);
    }
    DisposeDialog(d);
    SetPort((GrafPtr)gWin);
    if (item == dCancel) return;
    gSet.internet = next;
    settings_save(&gSet, gAppVol);
    render();
    /* Do not reset the adapter: ATZ may drop its network configuration. */
    err = serial_write(cmd + 1, cmd[0]);
    if (err != noErr) alert_err("Could not send the Internet dial command.", err);
    else if (gSet.localEcho) term_feed(&gTerm, cmd + 1, cmd[0]);
}

static void do_hangup(void)
{
    /* Hayes escape: one second of silence, +++, one second, ATH0 */
    pause_polling(70);
    serial_write((const unsigned char *)"+++", 3);
    pause_polling(70);
    serial_write((const unsigned char *)"ATH0\r", 5);
}

/* ------------------------------------------------------------------------
   Menu commands
   ------------------------------------------------------------------------ */
static void transfer_progress(long bytes)
{
    gTransferBytes = bytes;
    gStatusDirty = true;
    render();
}

static void do_send(void)
{
    SFReply file;
    Point where;
    OSErr err;
    const char *problem;
    if (!serial_is_open() || capture_active()) return;
    if (gSet.format != kFormat8N1 || gSet.xonxoff) {
        alert_err("For XMODEM, select 8-N-1 and turn off XON/XOFF in Settings.",0);
        return;
    }
    where.h=92; where.v=55;
    SFGetFile(where,(const unsigned char *)"\pSend to companion:",nil,-1,nil,nil,&file);
    SetPort((GrafPtr)gWin);
    HiliteMenu(0);
    if (!file.good) return;
    gSending=true;
    problem=send_file(&file,transfer_progress,&err);
    gSending=false;
    gTransferBytes=-1;
    gStatusDirty=true;
    if (problem) alert_err(problem,err);
    else term_puts(&gTerm,"\r\nFile sent. The companion confirmed the save.\r\n");
}

static void do_receive(void)
{
    SFReply file;
    Point where;
    Str255 text;
    DialogPtr d;
    short item, i;
    long size;
    OSErr err;
    const char *problem;
    if (!serial_is_open() || capture_active()) return;
    if (gSet.format != kFormat8N1 || gSet.xonxoff) {
        alert_err("For XMODEM, select 8-N-1 and turn off XON/XOFF in Settings.", 0);
        return;
    }
    d = GetNewDialog(134, nil, (WindowPtr)-1L);
    if (!d) { SysBeep(10); return; }
    SelectDialogItemText(d, 5, 0, 32767);
    show_dialog(d);
    size = -1;
    for (;;) {
        ModalDialog(nil, &item);
        if (item == 2) break;
        if (item != 1) continue;
        GetDialogItemText(item_handle(d, 5), text);
        if (!text[0]) { size = -1; break; }
        size = 0;
        for (i=1; i<=text[0]; ++i) {
            if (text[i]<'0' || text[i]>'9' || size>99999999L) break;
            size = size*10 + (text[i]-'0');
        }
        if (i>text[0]) break;
        alert_err("Enter a byte count up to 999999999 or leave it blank.", 0);
        SetPort((GrafPtr)d);
    }
    DisposeDialog(d);
    SetPort((GrafPtr)gWin);
    if (item == 2) return;
    where.h=104; where.v=60;
    SFPutFile(where, (const unsigned char *)"\pReceive file as:",
              (const unsigned char *)"\pDownload", nil, &file);
    if (!file.good) return;
    SetPort((GrafPtr)gWin);
    HiliteMenu(0);
    problem = receive_file(&file, size, transfer_progress, &err);
    if (!problem) {
        text[0]=0;
        pcatc(text, "Received "); pcatnum(text, gTransferBytes);
        pcatc(text, " bytes: "); pcat(text, file.fName);
        term_puts(&gTerm, "\r\n"); term_feed(&gTerm, text+1, text[0]);
        term_puts(&gTerm, "\r\n");
    }
    gTransferBytes = -1;
    gStatusDirty = true;
    if (problem) alert_err(problem, err);
}

static void do_menu(long result)
{
    short menu = HiWord(result);
    short item = LoWord(result);
    Str255 name;
    GrafPtr save;
    OSErr err;

    switch (menu) {
    case mApple:
        if (item == iAbout) {
            InitCursor();
            Alert(kAboutAlrt, nil);
        } else {
            GetMenuItemText(gAppleMenu, item, name);
            GetPort(&save);
            OpenDeskAcc(name);
            SetPort(save);
        }
        break;

    case mFile:
        switch (item) {
        case iSettings:
            do_settings_dialog();
            break;
        case iStartCapture:
            err = capture_start();
            if (err != noErr && err != 1) alert_err("The capture file could not be created.", err);
            gStatusDirty = true;
            break;
        case iStopCapture:
            capture_stop();
            gStatusDirty = true;
            break;
        case iSendFile: do_send(); break;
        case iReceive: do_receive(); break;
        case iQuit:
            gQuit = true;
            break;
        }
        break;

    case mEdit:
        if (!SystemEdit(item - 1)) {
            if (item == iCopy) copy_screen();
            else if (item == iPaste) paste_to_host();
        }
        break;

    case mConnect:
        switch (item) {
        case iDial:        do_dial(); break;
        case iInternet:    do_internet(); break;
        case iHangUp:      do_hangup(); break;
        case iBreak:       serial_break(); break;
        case iSendEsc:     send_byte(0x1B); break;
        case iClearScreen: term_clear(&gTerm); term_puts(&gTerm, "\033[H"); break;
        case iResetTerm:   term_reset(&gTerm); apply_term_settings(); break;
        }
        break;
    }
    HiliteMenu(0);
}

/* ------------------------------------------------------------------------
   Keyboard
   ------------------------------------------------------------------------ */
static short control_code(unsigned char c)
{
    if (c >= 'a' && c <= 'z') return (short)(c - 'a' + 1);
    if (c >= 'A' && c <= 'Z') return (short)(c - 'A' + 1);
    switch (c) {
    case '@': case '2': case ' ': return 0x00;
    case '[': case '{':           return 0x1B;   /* Esc */
    case '\\': case '|':          return 0x1C;
    case ']': case '}':           return 0x1D;
    case '^': case '6':           return 0x1E;
    case '_': case '-':           return 0x1F;
    case '?': case '/':           return 0x7F;
    }
    return -1;
}

static void send_arrow(unsigned char dir)
{
    unsigned char seq[3];
    seq[0] = 0x1B;
    seq[1] = gTerm.appCursorKeys ? 'O' : '[';
    seq[2] = dir;
    send_bytes(seq, 3);
}

static void do_key(EventRecord *e)
{
    unsigned char c = (unsigned char)(e->message & charCodeMask);
    short ctl;

    if (e->modifiers & cmdKey) {
        /* With "Command key acts as Control" on, Command-Shift-key reaches
           the menus and Command-key sends a Control code. With it off,
           menus get first refusal as usual. */
        Boolean menusFirst = !gSet.cmdIsCtrl || (e->modifiers & shiftKey) != 0;
        if (menusFirst && e->what == autoKey) return;  /* no repeating menus */
        if (menusFirst) {
            long m;
            adjust_menus();
            m = MenuKey((short)c);
            if (HiWord(m) != 0) {
                do_menu(m);
                return;
            }
        }
        ctl = control_code(c);
        if (ctl >= 0) send_byte((unsigned char)ctl);
        return;
    }

    switch (c) {
    case 0x1C: send_arrow('D'); break;      /* left  */
    case 0x1D: send_arrow('C'); break;      /* right */
    case 0x1E: send_arrow('A'); break;      /* up    */
    case 0x1F: send_arrow('B'); break;      /* down  */
    case 0x03: send_byte('\r'); break;      /* Enter */
    case 0x08: send_byte(gSet.bsIsDel ? 0x7F : 0x08); break;
    default:   send_byte(c); break;         /* includes keypad Clear = Esc */
    }
}

/* ------------------------------------------------------------------------
   Events
   ------------------------------------------------------------------------ */
static void do_mouse(EventRecord *e)
{
    WindowPtr w;
    short part = FindWindow(e->where, &w);
    Rect drag;

    switch (part) {
    case inMenuBar:
        adjust_menus();
        do_menu(MenuSelect(e->where));
        break;
    case inSysWindow:
        SystemClick(e, w);
        break;
    case inDrag:
        drag = QD(screenBits).bounds;
        InsetRect(&drag, 4, 4);
        DragWindow(w, e->where, &drag);
        break;
    case inContent:
        if (w != FrontWindow()) SelectWindow(w);
        break;
    }
}

static void do_event(EventRecord *e)
{
    switch (e->what) {
    case mouseDown:
        do_mouse(e);
        break;

    case keyDown:
    case autoKey:
        do_key(e);
        break;

    case updateEvt:
        if ((WindowPtr)e->message == gWin) do_update();
        break;

    case activateEvt:
        if ((WindowPtr)e->message == gWin) {
            gActive = (e->modifiers & activeFlag) != 0;
            render();
        }
        break;

    case diskEvt:
        if (HiWord(e->message) != noErr) {
            Point where;
            where.h = 112;
            where.v = 80;
            DILoad();
            DIBadMount(where, e->message);
            DIUnload();
        }
        break;
    }
}

static void idle(void)
{
    unsigned long now;

    poll_serial();

    now = TickCount();
    if (now - gBlinkTick >= kBlinkTicks) {
        gCursorPhase = !gCursorPhase;
        gBlinkTick = now;
    }
    if (needs_render()) render();
}

/* ------------------------------------------------------------------------
   Startup
   ------------------------------------------------------------------------ */
static void init_toolbox(void)
{
    /* The original 64K ROM has no MaxApplZone trap (A063). */
    MoreMasters();
    MoreMasters();

    InitGraf(&QD(thePort));
    InitFonts();
    FlushEvents(everyEvent, 0);
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(nil);
    InitCursor();
}

static void welcome(void)
{
    term_puts(&gTerm, "\033[1mMacOnline! 1.1\033[0m  BBS terminal for the Macintosh 128K and 512K\r\n\r\n");
    term_puts(&gTerm, "Connect menu: Dial for telephone, Internet BBS for a Wi-Fi modem.\r\n");
    term_puts(&gTerm, "File menu: Send File to the companion, or Receive File by XMODEM.\r\n");
    term_puts(&gTerm, "Command-key combinations send Control codes\r\n");
    term_puts(&gTerm, "(Command-[ is Esc); hold Shift too for menu shortcuts.\r\n\r\n");
}

int main(void)
{
    EventRecord e;

    init_toolbox();
    GetVol(nil, &gAppVol);
    settings_load(&gSet, gAppVol);

    term_init(&gTerm, term_reply_cb, term_text_cb, nil);
    apply_term_settings();

    setup_menus();
    setup_window();
    welcome();
    render();

    open_port();

    while (!gQuit) {
        SystemTask();
        if (GetNextEvent(everyEvent, &e)) do_event(&e);
        idle();
    }

    capture_stop();
    serial_close();
    return 0;
}
