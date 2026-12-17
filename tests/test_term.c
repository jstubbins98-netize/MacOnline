/*
 * Host-side unit tests for the MacOnline! terminal core.
 * Build and run with:  make -C tests
 */
#include <stdio.h>
#include <string.h>
#include "../src/term.h"

static int failures = 0;
static int checks = 0;

static unsigned char replyBuf[64];
static int replyLen = 0;
static char textBuf[4096];
static int textLen = 0;

static void on_reply(void *ctx, const unsigned char *d, short n)
{
    (void)ctx;
    memcpy(replyBuf + replyLen, d, (size_t)n);
    replyLen += n;
}

static void on_text(void *ctx, unsigned char c)
{
    (void)ctx;
    if (textLen < (int)sizeof textBuf - 1) textBuf[textLen++] = (char)c;
    textBuf[textLen] = 0;
}

#define CHECK(cond, msg) do { checks++; if (!(cond)) { failures++; \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, msg); } } while (0)

static void row_text(Term *t, int r, char *out)
{
    int c;
    for (c = 0; c < TERM_COLS; c++) out[c] = (char)term_cell_text(t, (short)r, (short)c);
    out[TERM_COLS] = 0;
    for (c = TERM_COLS - 1; c >= 0 && out[c] == ' '; c--) out[c] = 0;
}

static void fresh(Term *t)
{
    term_init(t, on_reply, on_text, NULL);
    replyLen = 0;
    textLen = 0;
    textBuf[0] = 0;
}

int main(void)
{
    static Term t;
    char line[TERM_COLS + 1];
    int i;

    /* Plain text and CR/LF */
    fresh(&t);
    term_puts(&t, "Hello\r\nWorld");
    row_text(&t, 0, line); CHECK(strcmp(line, "Hello") == 0, "row 0 text");
    row_text(&t, 1, line); CHECK(strcmp(line, "World") == 0, "row 1 text");
    CHECK(t.row == 1 && t.col == 5, "cursor after text");
    CHECK(strcmp(textBuf, "Hello\rWorld") == 0, "capture text uses CR line ends");

    /* Cursor addressing and erase */
    fresh(&t);
    term_puts(&t, "\x1b[5;10HX");
    CHECK(t.ch[4][9] == 'X', "CUP places char");
    term_puts(&t, "\x1b[2J");
    CHECK(t.ch[4][9] == ' ' && t.row == 0 && t.col == 0, "ED 2 clears and homes");

    /* Cursor position report (ANSI detection used by BBS software) */
    fresh(&t);
    term_puts(&t, "\x1b[12;34H\x1b[6n");
    CHECK(replyLen == 8 && memcmp(replyBuf, "\x1b[12;34R", 8) == 0, "DSR 6 reply");

    /* Device attributes */
    fresh(&t);
    term_puts(&t, "\x1b[c");
    CHECK(replyLen == 7 && memcmp(replyBuf, "\x1b[?1;0c", 7) == 0, "DA reply");

    /* SGR attributes */
    fresh(&t);
    term_puts(&t, "\x1b[1;7mA\x1b[0mB\x1b[4;31mC");
    CHECK(t.at[0][0] == (ATTR_BOLD | ATTR_INVERSE), "bold+inverse");
    CHECK(t.at[0][1] == 0, "reset");
    CHECK(t.at[0][2] == ATTR_UNDER, "underline, colour ignored");

    /* Deferred wrap at column 80 */
    fresh(&t);
    for (i = 0; i < TERM_COLS; i++) term_putc(&t, 'x');
    CHECK(t.row == 0 && t.col == TERM_COLS - 1 && t.wrapPending, "wrap pending");
    term_putc(&t, 'y');
    CHECK(t.row == 1 && t.col == 1 && t.ch[1][0] == 'y', "wrapped to next row");

    /* Full-screen scroll counts for blitting */
    fresh(&t);
    for (i = 0; i < TERM_ROWS - 1; i++) term_puts(&t, "\r\n");
    for (i = 0; i < TERM_ROWS; i++) t.dirty[i] = 0;
    t.scrolled = 0;
    term_puts(&t, "\r\nlast");
    CHECK(t.scrolled == 1, "scroll counted");
    CHECK(t.dirty[TERM_ROWS - 1] == 1 && t.dirty[0] == 0, "only new row dirty");

    /* Scroll region */
    fresh(&t);
    term_puts(&t, "\x1b[1;1Htop\x1b[24;1Hbottom");
    term_puts(&t, "\x1b[2;23r\x1b[23;1H\nnew");
    row_text(&t, 0, line); CHECK(strcmp(line, "top") == 0, "row outside region kept (top)");
    row_text(&t, 23, line); CHECK(strcmp(line, "bottom") == 0, "row outside region kept (bottom)");
    row_text(&t, 22, line); CHECK(strcmp(line, "new") == 0, "region scrolled");
    CHECK(t.scrolled == 0, "region scroll not blitted");

    /* Insert / delete characters */
    fresh(&t);
    term_puts(&t, "abcdef\x1b[1;3H\x1b[2@");
    row_text(&t, 0, line); CHECK(strcmp(line, "ab  cdef") == 0, "ICH");
    term_puts(&t, "\x1b[3P");
    row_text(&t, 0, line); CHECK(strcmp(line, "abdef") == 0, "DCH");

    /* Erase in line */
    fresh(&t);
    term_puts(&t, "0123456789\x1b[1;5H\x1b[K");
    row_text(&t, 0, line); CHECK(strcmp(line, "0123") == 0, "EL 0");
    term_puts(&t, "\x1b[1K");
    row_text(&t, 0, line); CHECK(strcmp(line, "") == 0, "EL 1");

    /* IBM PC box drawing becomes graphics cells */
    fresh(&t);
    {
        static const unsigned char box[] = { 0xC9, 0xCD, 0xBB, 0xDB, 0xB1, 0x82 };
        term_feed(&t, box, sizeof box);
    }
    CHECK((t.at[0][0] & ATTR_GFX) && t.ch[0][0] == (GFX_DOWN | GFX_RIGHT | GFX_DOUBLE), "double corner");
    CHECK((t.at[0][1] & ATTR_GFX) && t.ch[0][1] == (GFX_LEFT | GFX_RIGHT | GFX_DOUBLE), "double horizontal");
    CHECK((t.at[0][3] & ATTR_GFX) && t.ch[0][3] == GFX_FULL, "full block");
    CHECK((t.at[0][4] & ATTR_GFX) && t.ch[0][4] == GFX_SHADE_MED, "medium shade");
    CHECK(!(t.at[0][5] & ATTR_GFX) && t.ch[0][5] == 0x8E, "e-acute to Mac Roman");
    row_text(&t, 0, line); CHECK(memcmp(line, "+=+#:", 5) == 0, "ASCII fallback");

    /* PC graphics off: bytes pass through */
    fresh(&t);
    t.pcGraphics = 0;
    term_putc(&t, 0xC9);
    CHECK(!(t.at[0][0] & ATTR_GFX) && t.ch[0][0] == 0xC9, "pass-through when off");

    /* Auto line feed */
    fresh(&t);
    t.autoLF = 1;
    term_puts(&t, "one\rtwo");
    row_text(&t, 1, line); CHECK(strcmp(line, "two") == 0, "auto LF");
    CHECK(strcmp(textBuf, "one\rtwo") == 0, "auto LF capture has one CR");

    /* Bare LF (Unix host) still produces line breaks in capture */
    fresh(&t);
    term_puts(&t, "a\nb");
    CHECK(strcmp(textBuf, "a\rb") == 0, "bare LF capture");

    /* Save / restore cursor, private modes, BEL, CAN */
    fresh(&t);
    term_puts(&t, "\x1b[3;4H\x1b" "7\x1b[10;10H\x1b" "8");
    CHECK(t.row == 2 && t.col == 3, "DECSC/DECRC");
    term_puts(&t, "\x1b[?25l\x1b[?1h\x07\x07");
    CHECK(t.cursorVisible == 0 && t.appCursorKeys == 1 && t.bells == 2, "modes and bell");
    term_puts(&t, "\x1b[12\x18Z");
    CHECK(t.ch[2][3] == 'Z', "CAN aborts sequence");

    /* Control chars inside a CSI are executed */
    fresh(&t);
    term_puts(&t, "abc\x1b[\r2CX");
    CHECK(t.ch[0][2] == 'X', "CR inside CSI");

    /* Form feed clears */
    fresh(&t);
    term_puts(&t, "junk\x0cok");
    row_text(&t, 0, line); CHECK(strcmp(line, "ok") == 0, "FF clears screen");

    /* Huge parameters are clamped, not overflowed */
    fresh(&t);
    term_puts(&t, "\x1b[99999;99999HQ");
    CHECK(t.ch[TERM_ROWS - 1][TERM_COLS - 1] == 'Q', "clamped CUP");

    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
