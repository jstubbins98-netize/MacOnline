/*
 * term.c - MacOnline! VT100 / ANSI-BBS terminal emulator core
 *
 * Portable C. No Toolbox calls; see term.h.
 */
#include <string.h>
#include "term.h"

enum {
    S_NORMAL = 0,
    S_ESC,          /* got ESC */
    S_CSI,          /* got ESC [ */
    S_SKIP1         /* swallow one byte (ESC ( x, ESC ) x, ESC # x) */
};

#define ESC 0x1B

/* ------------------------------------------------------------------------
   IBM PC code page 437 -> Macintosh
   Values below 0x100 are Mac Roman characters. Values with 0x100 set are
   graphics codes (GFX_*) that the front end draws with QuickDraw.
   ------------------------------------------------------------------------ */
#define G(x) (0x100 | (x))
#define U  GFX_UP
#define D  GFX_DOWN
#define L  GFX_LEFT
#define R  GFX_RIGHT
#define DB GFX_DOUBLE

static const unsigned short kCP437[128] = {
    /* 80 */ 0x82, 0x9F, 0x8E, 0x89, 0x8A, 0x88, 0x8C, 0x8D,
             0x90, 0x91, 0x8F, 0x95, 0x94, 0x93, 0x80, 0x81,
    /* 90 */ 0x83, 0xBE, 0xAE, 0x99, 0x9A, 0x98, 0x9E, 0x9D,
             0xD8, 0x85, 0x86, 0xA2, 0xA3, 0xB4, 'P',  0xC4,
    /* A0 */ 0x87, 0x92, 0x97, 0x9C, 0x96, 0x84, 0xBB, 0xBC,
             0xC0, '-',  0xC2, '/',  '/',  0xC1, 0xC7, 0xC8,
    /* B0 */ G(GFX_SHADE_LIGHT), G(GFX_SHADE_MED), G(GFX_SHADE_DARK), G(U|D),
             G(U|D|L), G(U|D|L|DB), G(U|D|L|DB), G(D|L|DB),
             G(D|L|DB), G(U|D|L|DB), G(U|D|DB), G(D|L|DB),
             G(U|L|DB), G(U|L|DB), G(U|L|DB), G(D|L),
    /* C0 */ G(U|R), G(U|L|R), G(D|L|R), G(U|D|R),
             G(L|R), G(U|D|L|R), G(U|D|R|DB), G(U|D|R|DB),
             G(U|R|DB), G(D|R|DB), G(U|L|R|DB), G(D|L|R|DB),
             G(U|D|R|DB), G(L|R|DB), G(U|D|L|R|DB), G(U|L|R|DB),
    /* D0 */ G(U|L|R|DB), G(D|L|R|DB), G(D|L|R|DB), G(U|R|DB),
             G(U|R|DB), G(D|R|DB), G(D|R|DB), G(U|D|L|R|DB),
             G(U|D|L|R|DB), G(U|L), G(D|R), G(GFX_FULL),
             G(GFX_LOWER_HALF), G(GFX_LEFT_HALF), G(GFX_RIGHT_HALF), G(GFX_UPPER_HALF),
    /* E0 */ 'a',  0xA7, 'G',  0xB9, 0xB7, 's',  0xB5, 't',
             'O',  'O',  0xBD, 'd',  0xB0, 'o',  'e',  'n',
    /* F0 */ '=',  0xB1, 0xB3, 0xB2, '|',  '|',  0xD6, 0xC5,
             0xA1, 0xE1, '.',  0xC3, 'n',  '2',  G(GFX_SMALL_SQ), ' '
};

#undef U
#undef D
#undef L
#undef R
#undef DB
#undef G

/* ------------------------------------------------------------------------ */

static short clampi(short v, short lo, short hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void mark(Term *t, short r)
{
    t->dirty[r] = 1;
}

static void blank_cells(Term *t, short r, short c0, short c1)
{
    /* clear columns c0 .. c1-1 of row r */
    short c;
    if (c0 < 0) c0 = 0;
    if (c1 > TERM_COLS) c1 = TERM_COLS;
    for (c = c0; c < c1; c++) {
        t->ch[r][c] = ' ';
        t->at[r][c] = 0;
    }
    mark(t, r);
}

static void blank_row(Term *t, short r)
{
    blank_cells(t, r, 0, TERM_COLS);
}

static void scroll_up(Term *t, short top, short bot, short n)
{
    short r, span = bot - top + 1;
    if (n <= 0 || span <= 0) return;
    if (n > span) n = span;

    if (n < span) {
        memmove(t->ch[top], t->ch[top + n], (unsigned long)(span - n) * TERM_COLS);
        memmove(t->at[top], t->at[top + n], (unsigned long)(span - n) * TERM_COLS);
    }

    if (top == 0 && bot == TERM_ROWS - 1) {
        /* Whole screen: the front end can blit, so dirty flags travel with
           their rows and only the new rows need drawing. */
        if (n < span)
            memmove(&t->dirty[0], &t->dirty[n], (unsigned long)(span - n));
        t->scrolled += n;
        for (r = bot - n + 1; r <= bot; r++) blank_row(t, r);
    } else {
        for (r = bot - n + 1; r <= bot; r++) blank_row(t, r);
        for (r = top; r <= bot; r++) mark(t, r);
    }
}

static void scroll_down(Term *t, short top, short bot, short n)
{
    short r, span = bot - top + 1;
    if (n <= 0 || span <= 0) return;
    if (n > span) n = span;

    if (n < span) {
        memmove(t->ch[top + n], t->ch[top], (unsigned long)(span - n) * TERM_COLS);
        memmove(t->at[top + n], t->at[top], (unsigned long)(span - n) * TERM_COLS);
    }
    for (r = top; r < top + n; r++) blank_row(t, r);
    for (r = top; r <= bot; r++) mark(t, r);
}

static void line_feed(Term *t)
{
    if (t->row == t->bottom)
        scroll_up(t, t->top, t->bottom, 1);
    else if (t->row < TERM_ROWS - 1)
        t->row++;
}

static void reverse_index(Term *t)
{
    if (t->row == t->top)
        scroll_down(t, t->top, t->bottom, 1);
    else if (t->row > 0)
        t->row--;
}

static void emit_text(Term *t, unsigned char c)
{
    if (t->text) t->text(t->ctx, c);
    t->lastText = c;
}

static void send_reply(Term *t, const unsigned char *s, short len)
{
    if (t->reply) t->reply(t->ctx, s, len);
}

static short put_num(unsigned char *buf, short n)
{
    unsigned char tmp[6];
    short i = 0, len = 0;
    if (n <= 0) { buf[0] = '0'; return 1; }
    while (n > 0 && i < 6) { tmp[i++] = (unsigned char)('0' + n % 10); n /= 10; }
    while (i > 0) buf[len++] = tmp[--i];
    return len;
}

/* Place one glyph at the cursor and advance. */
static void put_glyph(Term *t, unsigned char c, unsigned char gfx)
{
    if (t->wrapPending) {
        t->wrapPending = 0;
        if (t->autoWrap) {
            t->col = 0;
            line_feed(t);
            emit_text(t, '\r');
        }
    }

    t->ch[t->row][t->col] = c;
    t->at[t->row][t->col] = (unsigned char)(t->attr | (gfx ? ATTR_GFX : 0));
    mark(t, t->row);

    emit_text(t, gfx ? term_gfx_ascii(c) : c);

    if (t->col >= TERM_COLS - 1) {
        if (t->autoWrap) t->wrapPending = 1;
    } else {
        t->col++;
    }
}

static void print_char(Term *t, unsigned char c)
{
    if (c >= 0x80 && t->pcGraphics) {
        unsigned short m = kCP437[c - 0x80];
        if (m & 0x100)
            put_glyph(t, (unsigned char)(m & 0xFF), 1);
        else
            put_glyph(t, (unsigned char)m, 0);
    } else {
        put_glyph(t, c, 0);
    }
}

/* ------------------------------------------------------------------------
   CSI dispatch
   ------------------------------------------------------------------------ */

static short param(Term *t, short i, short def)
{
    if (i <= t->nparams && i < TERM_MAXPARAMS && t->params[i] > 0)
        return t->params[i];
    return def;
}

static void cursor_to(Term *t, short r, short c)
{
    t->row = clampi(r, 0, TERM_ROWS - 1);
    t->col = clampi(c, 0, TERM_COLS - 1);
    t->wrapPending = 0;
}

static void do_sgr(Term *t)
{
    short i;
    for (i = 0; i <= t->nparams && i < TERM_MAXPARAMS; i++) {
        switch (t->params[i]) {
        case 0:  t->attr = 0; break;
        case 1:  t->attr |= ATTR_BOLD; break;
        case 4:  t->attr |= ATTR_UNDER; break;
        case 7:  t->attr |= ATTR_INVERSE; break;
        case 22: t->attr &= (unsigned char)~ATTR_BOLD; break;
        case 24: t->attr &= (unsigned char)~ATTR_UNDER; break;
        case 27: t->attr &= (unsigned char)~ATTR_INVERSE; break;
        default:
            /* Colours (30-49), blink (5) etc. have no meaning on a
               one-bit display and are ignored. */
            break;
        }
    }
}

static void erase_display(Term *t, short mode)
{
    short r;
    switch (mode) {
    case 0:
        blank_cells(t, t->row, t->col, TERM_COLS);
        for (r = t->row + 1; r < TERM_ROWS; r++) blank_row(t, r);
        break;
    case 1:
        for (r = 0; r < t->row; r++) blank_row(t, r);
        blank_cells(t, t->row, 0, t->col + 1);
        break;
    default:
        term_clear(t);
        /* ANSI.SYS (and so most BBS software) homes the cursor on ESC[2J */
        cursor_to(t, 0, 0);
        break;
    }
}

static void erase_line(Term *t, short mode)
{
    switch (mode) {
    case 0:  blank_cells(t, t->row, t->col, TERM_COLS); break;
    case 1:  blank_cells(t, t->row, 0, t->col + 1); break;
    default: blank_row(t, t->row); break;
    }
}

static void insert_chars(Term *t, short n)
{
    short r = t->row, c;
    if (n > TERM_COLS - t->col) n = TERM_COLS - t->col;
    for (c = TERM_COLS - 1; c >= t->col + n; c--) {
        t->ch[r][c] = t->ch[r][c - n];
        t->at[r][c] = t->at[r][c - n];
    }
    blank_cells(t, r, t->col, t->col + n);
}

static void delete_chars(Term *t, short n)
{
    short r = t->row, c;
    if (n > TERM_COLS - t->col) n = TERM_COLS - t->col;
    for (c = t->col; c < TERM_COLS - n; c++) {
        t->ch[r][c] = t->ch[r][c + n];
        t->at[r][c] = t->at[r][c + n];
    }
    blank_cells(t, r, TERM_COLS - n, TERM_COLS);
}

static void set_mode(Term *t, unsigned char on)
{
    short i;
    if (t->priv != '?') return;            /* ANSI modes: nothing useful */
    for (i = 0; i <= t->nparams && i < TERM_MAXPARAMS; i++) {
        switch (t->params[i]) {
        case 1:  t->appCursorKeys = on; break;
        case 7:  t->autoWrap = on; if (!on) t->wrapPending = 0; break;
        case 25: t->cursorVisible = on; mark(t, t->row); break;
        }
    }
}

static void do_csi(Term *t, unsigned char f)
{
    short n = param(t, 0, 1);
    unsigned char buf[16];
    short len;

    switch (f) {
    case 'A':   /* cursor up */
        if (t->row >= t->top) cursor_to(t, t->row - n < t->top ? t->top : t->row - n, t->col);
        else cursor_to(t, t->row - n, t->col);
        break;
    case 'B': case 'e':     /* cursor down */
        if (t->row <= t->bottom) cursor_to(t, t->row + n > t->bottom ? t->bottom : t->row + n, t->col);
        else cursor_to(t, t->row + n, t->col);
        break;
    case 'C': case 'a': cursor_to(t, t->row, t->col + n); break;
    case 'D':           cursor_to(t, t->row, t->col - n); break;
    case 'E':           cursor_to(t, t->row + n, 0); break;
    case 'F':           cursor_to(t, t->row - n, 0); break;
    case 'G': case '`': cursor_to(t, t->row, n - 1); break;
    case 'd':           cursor_to(t, n - 1, t->col); break;
    case 'H': case 'f': cursor_to(t, param(t, 0, 1) - 1, param(t, 1, 1) - 1); break;

    case 'J': erase_display(t, t->params[0]); break;
    case 'K': erase_line(t, t->params[0]); break;

    case 'L':   /* insert lines */
        if (t->row >= t->top && t->row <= t->bottom) {
            scroll_down(t, t->row, t->bottom, n);
            t->col = 0; t->wrapPending = 0;
        }
        break;
    case 'M':   /* delete lines */
        if (t->row >= t->top && t->row <= t->bottom) {
            scroll_up(t, t->row, t->bottom, n);
            t->col = 0; t->wrapPending = 0;
        }
        break;
    case 'S': scroll_up(t, t->top, t->bottom, n); break;
    case 'T': scroll_down(t, t->top, t->bottom, n); break;

    case '@': insert_chars(t, n); break;
    case 'P': delete_chars(t, n); break;
    case 'X': blank_cells(t, t->row, t->col, t->col + n); break;

    case 'm': do_sgr(t); break;

    case 'r': {
        short top = param(t, 0, 1) - 1;
        short bot = param(t, 1, TERM_ROWS) - 1;
        top = clampi(top, 0, TERM_ROWS - 1);
        bot = clampi(bot, 0, TERM_ROWS - 1);
        if (top < bot) {
            t->top = top;
            t->bottom = bot;
            cursor_to(t, 0, 0);
        }
        break;
    }

    case 's':
        t->savRow = t->row; t->savCol = t->col; t->savAttr = t->attr;
        break;
    case 'u':
        cursor_to(t, t->savRow, t->savCol); t->attr = t->savAttr;
        break;

    case 'n':   /* device status report */
        if (t->params[0] == 6) {
            len = 0;
            buf[len++] = ESC; buf[len++] = '[';
            len += put_num(buf + len, (short)(t->row + 1));
            buf[len++] = ';';
            len += put_num(buf + len, (short)(t->col + 1));
            buf[len++] = 'R';
            send_reply(t, buf, len);
        } else if (t->params[0] == 5) {
            static const unsigned char ok[] = { ESC, '[', '0', 'n' };
            send_reply(t, ok, 4);
        }
        break;

    case 'c':   /* device attributes: "VT100 with no options" */
        if (t->priv == 0 && t->params[0] == 0) {
            static const unsigned char da[] = { ESC, '[', '?', '1', ';', '0', 'c' };
            send_reply(t, da, 7);
        }
        break;

    case 'h': set_mode(t, 1); break;
    case 'l': set_mode(t, 0); break;

    default:
        break;  /* unsupported: ignore quietly */
    }
}

/* ------------------------------------------------------------------------
   Control characters (valid in every state, as on a real VT100)
   ------------------------------------------------------------------------ */

static void do_control(Term *t, unsigned char c)
{
    switch (c) {
    case 0x07:          /* BEL */
        t->bells++;
        break;
    case 0x08:          /* BS */
        if (t->col > 0) t->col--;
        t->wrapPending = 0;
        break;
    case 0x09:          /* HT: fixed stops every 8 columns */
        t->col = clampi((short)((t->col / 8 + 1) * 8), 0, TERM_COLS - 1);
        t->wrapPending = 0;
        break;
    case 0x0A: case 0x0B:   /* LF, VT */
        line_feed(t);
        if (t->lastText != '\r') emit_text(t, '\r');
        else t->lastText = 0x0A;
        break;
    case 0x0C:          /* FF: BBS software uses this to clear the screen */
        term_clear(t);
        cursor_to(t, 0, 0);
        break;
    case 0x0D:          /* CR */
        t->col = 0;
        t->wrapPending = 0;
        emit_text(t, '\r');
        if (t->autoLF) {
            line_feed(t);
            t->lastText = 0x0A;
        }
        break;
    case 0x18: case 0x1A:   /* CAN, SUB: abort sequence */
        t->state = S_NORMAL;
        break;
    case ESC:
        t->state = S_ESC;
        break;
    default:
        break;          /* NUL, SO, SI, XON, XOFF ...: ignore */
    }
}

static void begin_csi(Term *t)
{
    short i;
    t->state = S_CSI;
    t->priv = 0;
    t->nparams = 0;
    for (i = 0; i < TERM_MAXPARAMS; i++) t->params[i] = 0;
}

void term_putc(Term *t, unsigned char c)
{
    if (c < 0x20) {
        do_control(t, c);
        return;
    }
    if (c == 0x7F) return;  /* DEL is padding */

    switch (t->state) {
    case S_NORMAL:
        print_char(t, c);
        break;

    case S_ESC:
        t->state = S_NORMAL;
        switch (c) {
        case '[': begin_csi(t); break;
        case '7': t->savRow = t->row; t->savCol = t->col; t->savAttr = t->attr; break;
        case '8': cursor_to(t, t->savRow, t->savCol); t->attr = t->savAttr; break;
        case 'D': line_feed(t); break;
        case 'M': reverse_index(t); break;
        case 'E': t->col = 0; t->wrapPending = 0; line_feed(t); break;
        case 'c': term_reset(t); break;
        case '(': case ')': case '#': t->state = S_SKIP1; break;
        default:  break;    /* ESC = , ESC > , ESC H ... ignored */
        }
        break;

    case S_SKIP1:
        t->state = S_NORMAL;
        break;

    case S_CSI:
        if (c >= '0' && c <= '9') {
            if (t->nparams < TERM_MAXPARAMS) {
                short v = t->params[t->nparams];
                if (v < 1000) t->params[t->nparams] = (short)(v * 10 + (c - '0'));
            }
        } else if (c == ';') {
            if (t->nparams < TERM_MAXPARAMS) t->nparams++;
        } else if (c == '?' || c == '>' || c == '=') {
            t->priv = c;
        } else if (c >= 0x40 && c <= 0x7E) {
            t->state = S_NORMAL;
            do_csi(t, c);
        } else if (c >= 0x80) {
            t->state = S_NORMAL;    /* garbage: drop the sequence */
        }
        /* 0x20-0x2F intermediates are ignored */
        break;
    }
}

void term_feed(Term *t, const unsigned char *data, long len)
{
    while (len-- > 0) term_putc(t, *data++);
}

void term_puts(Term *t, const char *s)
{
    while (*s) term_putc(t, (unsigned char)*s++);
}

/* ------------------------------------------------------------------------ */

void term_mark_all_dirty(Term *t)
{
    short r;
    for (r = 0; r < TERM_ROWS; r++) t->dirty[r] = 1;
    t->scrolled = 0;
}

void term_clear(Term *t)
{
    memset(t->ch, ' ', sizeof t->ch);
    memset(t->at, 0, sizeof t->at);
    term_mark_all_dirty(t);
}

void term_reset(Term *t)
{
    term_clear(t);
    t->row = t->col = 0;
    t->savRow = t->savCol = 0;
    t->savAttr = 0;
    t->attr = 0;
    t->top = 0;
    t->bottom = TERM_ROWS - 1;
    t->state = S_NORMAL;
    t->priv = 0;
    t->nparams = 0;
    t->wrapPending = 0;
    t->autoWrap = 1;
    t->cursorVisible = 1;
    t->appCursorKeys = 0;
    t->bells = 0;
    t->lastText = 0;
}

void term_init(Term *t, TermReplyProc reply, TermTextProc text, void *ctx)
{
    memset(t, 0, sizeof *t);
    t->reply = reply;
    t->text = text;
    t->ctx = ctx;
    t->pcGraphics = 1;
    term_reset(t);
}

unsigned char term_gfx_ascii(unsigned char code)
{
    if (code >= GFX_BLOCKS) {
        switch (code) {
        case GFX_SHADE_LIGHT: return '.';
        case GFX_SHADE_MED:   return ':';
        default:              return '#';
        }
    } else {
        unsigned char vert = (unsigned char)(code & (GFX_UP | GFX_DOWN));
        unsigned char horz = (unsigned char)(code & (GFX_LEFT | GFX_RIGHT));
        if (vert && horz) return '+';
        if (vert) return '|';
        if (horz) return (code & GFX_DOUBLE) ? '=' : '-';
        return ' ';
    }
}

unsigned char term_cell_text(const Term *t, short row, short col)
{
    if (t->at[row][col] & ATTR_GFX) return term_gfx_ascii(t->ch[row][col]);
    return t->ch[row][col];
}
