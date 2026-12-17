/*
 * capture.c - save incoming text to a TEXT file
 *
 * The terminal core passes plain text (escape sequences removed, PC
 * graphics converted to ASCII, CR line ends). It is buffered here and
 * written in 512-byte blocks to keep floppy access down.
 */
#include "capture.h"

#define kCapBufSize 512

static short   gCapRef = 0;
static short   gCapVol = 0;
static Boolean gCapOn = false;
static Str63   gCapName;
static unsigned char gCapBuf[kCapBufSize];
static short   gCapLen = 0;

static void flush_buf(void)
{
    long count = gCapLen;
    if (gCapOn && gCapLen > 0) {
        if (FSWrite(gCapRef, &count, (Ptr)gCapBuf) != noErr) {
            /* Disk full or ejected: stop quietly rather than loop on errors */
            gCapLen = 0;
            capture_stop();
            SysBeep(10);
            return;
        }
    }
    gCapLen = 0;
}

OSErr capture_start(void)
{
    SFReply reply;
    Point where;
    OSErr err;
    short i;

    if (gCapOn) capture_stop();

    where.h = 104;
    where.v = 60;
    SFPutFile(where, (const unsigned char *)"\pSave captured text as:", (const unsigned char *)"\pBBS Capture", nil, &reply);
    if (!reply.good) return 1;

    err = Create(reply.fName, reply.vRefNum, 'ttxt', 'TEXT');
    if (err != noErr && err != dupFNErr) return err;

    err = mac_open_file(reply.fName, reply.vRefNum, &gCapRef);
    if (err != noErr) return err;

    /* Replace any existing contents */
    SetEOF(gCapRef, 0);

    gCapVol = reply.vRefNum;
    for (i = 0; i <= reply.fName[0] && i < 64; i++) gCapName[i] = reply.fName[i];
    if (gCapName[0] > 63) gCapName[0] = 63;
    gCapLen = 0;
    gCapOn = true;
    return noErr;
}

void capture_stop(void)
{
    if (!gCapOn) return;
    flush_buf();
    if (!gCapOn) return;        /* flush_buf may have stopped us on error */
    gCapOn = false;
    FSClose(gCapRef);
    FlushVol(nil, gCapVol);
}

Boolean capture_active(void)
{
    return gCapOn;
}

void capture_putc(unsigned char c)
{
    if (!gCapOn) return;
    gCapBuf[gCapLen++] = c;
    if (gCapLen >= kCapBufSize) flush_buf();
}

const unsigned char *capture_name(void)
{
    return gCapName;
}
