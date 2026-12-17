/*
 * settings.h - MacOnline! user settings, saved next to the application
 */
#ifndef MACONLINE_SETTINGS_H
#define MACONLINE_SETTINGS_H

#include "compat.h"

#include "internet.h"
#define kSettingsVersion 2

enum { kPortModem = 0, kPortPrinter = 1 };

enum {
    kBaud300 = 0, kBaud1200, kBaud2400, kBaud4800, kBaud9600, kBaud19200,
    kBaudCount
};

enum { kFormat8N1 = 0, kFormat7E1 = 1 };

typedef struct Settings {
    short   version;
    short   size;           /* sizeof(Settings) when saved */
    short   port;           /* kPortModem / kPortPrinter */
    short   baud;           /* kBaud300 ... kBaud19200 */
    short   format;         /* kFormat8N1 / kFormat7E1 */
    Boolean xonxoff;        /* software flow control */
    Boolean localEcho;      /* show what you type */
    Boolean cmdIsCtrl;      /* Command-key combinations send Control codes */
    Boolean bsIsDel;        /* Backspace sends DEL (0x7F) instead of BS */
    Boolean pcGraphics;     /* IBM PC ANSI graphics */
    Boolean autoLF;         /* add LF after incoming CR */
    Str63   phone;          /* last number dialled */
    Str63   initStr;        /* modem init string, e.g. ATZ */
    Str31   dialCmd;        /* dial prefix, e.g. ATDT */
    InternetDial internet;  /* appended to preserve version 1 settings */
} Settings;

void  settings_default(Settings *s);
OSErr settings_load(Settings *s, short vRefNum);
OSErr settings_save(const Settings *s, short vRefNum);

/* Human-readable speed, e.g. "\p2400" */
const unsigned char *settings_baud_name(short baud);

#endif
