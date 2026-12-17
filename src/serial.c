/*
 * serial.c - MacOnline! serial port access
 *
 * Uses the Serial Driver exactly as described in Inside Macintosh II,
 * chapter 9, which is what the 64K ROM in the Macintosh 128K and 512K
 * provides:
 *
 *   .AIn / .AOut   modem port   (port A)
 *   .BIn / .BOut   printer port (port B)
 *
 * The driver's built-in input buffer is only 64 bytes, which overflows
 * quickly while the screen is being redrawn, so a larger buffer is
 * installed with SerSetBuf. On a 128K Mac memory is tight, so the buffer
 * is a modest 2K.
 */
#include "serial.h"

#define kInBufSize 2048

static short gInRef  = 0;
static short gOutRef = 0;
static Ptr   gInBuf  = nil;
static Boolean gOpen = false;

static short baud_constant(short baud)
{
    switch (baud) {
    case kBaud300:   return baud300;
    case kBaud1200:  return baud1200;
    case kBaud2400:  return baud2400;
    case kBaud4800:  return baud4800;
    case kBaud9600:  return baud9600;
    case kBaud19200: return baud19200;
    }
    return baud2400;
}

Boolean serial_is_open(void)
{
    return gOpen;
}

OSErr serial_open(const Settings *s)
{
    OSErr err;
    short config;
    SerShk hs = {0};

    serial_close();

    if (s->port == kPortPrinter) {
        err = OpenDriver((const unsigned char *)"\p.BOut", &gOutRef);
        if (err == noErr) err = OpenDriver((const unsigned char *)"\p.BIn", &gInRef);
    } else {
        err = OpenDriver((const unsigned char *)"\p.AOut", &gOutRef);
        if (err == noErr) err = OpenDriver((const unsigned char *)"\p.AIn", &gInRef);
    }
    if (err != noErr) return err;

    config = baud_constant(s->baud);
    if (s->format == kFormat7E1)
        config += data7 + evenParity + stop10;
    else
        config += data8 + noParity + stop10;

    /* Configure both halves of the port. */
    err = SerReset(gOutRef, config);
    if (err == noErr) err = SerReset(gInRef, config);
    if (err != noErr) return err;

    gInBuf = NewPtr(kInBufSize);
    if (gInBuf != nil) SerSetBuf(gInRef, gInBuf, kInBufSize);

    /* Handshaking. Hardware (CTS) handshaking needs a cable most users of
       the original Mac never had, so only XON/XOFF is offered. */
    hs.fXOn  = s->xonxoff ? 1 : 0;     /* obey XON/XOFF from the host */
    hs.fCTS  = 0;
    hs.xOn   = 0x11;
    hs.xOff  = 0x13;
    hs.errs  = 0;
    hs.evts  = 0;
    hs.fInX  = s->xonxoff ? 1 : 0;     /* send XOFF when our buffer fills */
    SerHShake(gOutRef, &hs);
    SerHShake(gInRef, &hs);

    gOpen = true;
    return noErr;
}

void serial_close(void)
{
    if (!gOpen) return;

    /* All reads and writes are synchronous; no pending I/O to cancel. */
    /* Give the driver back its own buffer before ours goes away. */
    SerSetBuf(gInRef, nil, 0);
    CloseDriver(gInRef);
    CloseDriver(gOutRef);

    if (gInBuf != nil) {
        DisposePtr(gInBuf);
        gInBuf = nil;
    }
    gOpen = false;
}

long serial_read(unsigned char *buf, long max)
{
    long count = 0;

    if (!gOpen) return 0;
    if (SerGetBuf(gInRef, &count) != noErr || count <= 0) return 0;
    if (count > max) count = max;
    if (FSRead(gInRef, &count, (Ptr)buf) != noErr) return 0;
    return count;
}

OSErr serial_write(const unsigned char *buf, long len)
{
    long count = len;
    if (!gOpen) return notOpenErr;
    if (len <= 0) return noErr;
    return FSWrite(gOutRef, &count, (Ptr)buf);
}

void serial_break(void)
{
#ifdef MACONLINE_MULTIVERSAL
    LONGINT done;
#else
    unsigned long done;
#endif
    if (!gOpen) return;
    SerSetBrk(gOutRef);
    Delay(15, &done);
    SerClrBrk(gOutRef);
}
