/*
 * term.h - MacOnline! terminal emulator core
 *
 * A small VT100 / ANSI-BBS emulator. This module is pure C with no
 * Toolbox dependencies, so it can be unit-tested on a modern machine
 * (see tests/test_term.c) and compiled unchanged for the 68000.
 *
 * The screen is a fixed 80x24 grid of character cells. Each cell holds a
 * character byte and an attribute byte. When ATTR_GFX is set, the character
 * byte is a graphics code (box-drawing line segments or a block/shade
 * glyph) that the Mac front end draws with QuickDraw, so IBM PC ANSI art
 * looks right even though the Mac fonts have no such characters.
 */
#ifndef MACONLINE_TERM_H
#define MACONLINE_TERM_H

#define TERM_COLS       80
#define TERM_ROWS       24
#define TERM_MAXPARAMS  8

/* Cell attributes */
#define ATTR_BOLD       0x01
#define ATTR_UNDER      0x02
#define ATTR_INVERSE    0x04
#define ATTR_GFX        0x08    /* ch[] holds a GFX_ code, not a character */

/* Graphics codes for box drawing: OR together line segments */
#define GFX_UP          0x01
#define GFX_DOWN        0x02
#define GFX_LEFT        0x04
#define GFX_RIGHT       0x08
#define GFX_DOUBLE      0x10
#define GFX_LINEMASK    0x0F

/* Graphics codes for blocks and shades (always >= GFX_BLOCKS) */
#define GFX_BLOCKS      0x20
#define GFX_SHADE_LIGHT 0x20
#define GFX_SHADE_MED   0x21
#define GFX_SHADE_DARK  0x22
#define GFX_FULL        0x23
#define GFX_LOWER_HALF  0x24
#define GFX_UPPER_HALF  0x25
#define GFX_LEFT_HALF   0x26
#define GFX_RIGHT_HALF  0x27
#define GFX_SMALL_SQ    0x28

/* Called when the emulator must answer the host (cursor position reports,
   device attributes). The front end sends these bytes out the serial port. */
typedef void (*TermReplyProc)(void *ctx, const unsigned char *data, short len);

/* Called with a plain-text version of everything printed (for capture).
   Line ends are delivered as a single '\r' (Macintosh convention). */
typedef void (*TermTextProc)(void *ctx, unsigned char c);

typedef struct Term {
    unsigned char ch[TERM_ROWS][TERM_COLS];
    unsigned char at[TERM_ROWS][TERM_COLS];
    unsigned char dirty[TERM_ROWS];     /* row needs redrawing */

    short row, col;                     /* cursor position, 0-based */
    short savRow, savCol;
    unsigned char savAttr;
    unsigned char attr;                 /* current drawing attributes */
    short top, bottom;                  /* scrolling region, inclusive */

    unsigned char state;                /* parser state */
    unsigned char priv;                 /* CSI private marker ('?', '>', '=') */
    short params[TERM_MAXPARAMS];
    short nparams;                      /* index of the parameter being parsed */

    unsigned char wrapPending;          /* VT100 deferred auto-wrap */
    unsigned char autoWrap;
    unsigned char cursorVisible;
    unsigned char appCursorKeys;        /* DECCKM: arrows send ESC O x */

    unsigned char pcGraphics;           /* translate IBM PC code page 437 */
    unsigned char autoLF;               /* treat incoming CR as CR+LF */

    short scrolled;                     /* whole-screen scrolls since last
                                           render; lets the front end blit */
    short bells;                        /* BEL characters received */
    unsigned char lastText;             /* last byte given to text proc */

    TermReplyProc reply;
    TermTextProc  text;
    void         *ctx;
} Term;

void term_init(Term *t, TermReplyProc reply, TermTextProc text, void *ctx);
void term_reset(Term *t);
void term_clear(Term *t);
void term_feed(Term *t, const unsigned char *data, long len);
void term_putc(Term *t, unsigned char c);
void term_puts(Term *t, const char *s);
void term_mark_all_dirty(Term *t);

/* Plain-text equivalent of a cell (graphics become + - | # etc.). */
unsigned char term_cell_text(const Term *t, short row, short col);

/* ASCII fallback for a graphics code. */
unsigned char term_gfx_ascii(unsigned char code);

#endif
