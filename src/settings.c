/*
 * settings.c - load and save MacOnline! settings
 *
 * Systems 1 through 6 have no Preferences folder, so the settings file
 * lives in the same folder as the application (the default volume at
 * launch). The file is a raw copy of the Settings struct.
 */
#include "settings.h"
#include <stddef.h>

static const unsigned char kSettingsName[] = "\pMacOnline! Settings";

static void pcopy(unsigned char *dst, const unsigned char *src, short max)
{
    short i, n = src[0];
    if (n > max) n = max;
    dst[0] = (unsigned char)n;
    for (i = 1; i <= n; i++) dst[i] = src[i];
}

void settings_default(Settings *s)
{
    Settings empty = {0};
    *s = empty;
    s->version   = kSettingsVersion;
    s->size      = sizeof(Settings);
    s->port      = kPortModem;
    s->baud      = kBaud2400;
    s->format    = kFormat8N1;
    s->xonxoff   = false;
    s->localEcho = false;
    s->cmdIsCtrl = true;
    s->bsIsDel   = false;
    s->pcGraphics = true;
    s->autoLF    = false;
    pcopy(s->internet.port, (const unsigned char *)"\p23", 5);
    pcopy(s->internet.prefix, (const unsigned char *)"\pATDT", 31);
    pcopy(s->initStr, (const unsigned char *)"\pATZ", 63);
    pcopy(s->dialCmd, (const unsigned char *)"\pATDT", 31);
}

OSErr settings_load(Settings *s, short vRefNum)
{
    Settings tmp;
    short ref;
    long count;
    OSErr err;

    settings_default(s);

    err = mac_open_file(kSettingsName, vRefNum, &ref);
    if (err != noErr) return err;

    tmp = *s;
    count = sizeof(Settings);
    err = FSRead(ref, &count, (Ptr)&tmp);
    FSClose(ref);

    if (err != noErr && err != eofErr) return err;
    if (tmp.version == 1 && count == offsetof(Settings, internet) && tmp.size == count) {
        tmp.version = kSettingsVersion;
        tmp.size = sizeof(Settings);
        count = sizeof(Settings);
    }
    if (count != sizeof(Settings) ||
        tmp.version != kSettingsVersion ||
        tmp.size != sizeof(Settings))
        return noErr;               /* old or foreign file: keep defaults */

    if (tmp.port < kPortModem || tmp.port > kPortPrinter) tmp.port = kPortModem;
    if (tmp.baud < 0 || tmp.baud >= kBaudCount) tmp.baud = kBaud2400;
    if (tmp.format != kFormat7E1) tmp.format = kFormat8N1;
    if (tmp.phone[0] > 63) tmp.phone[0] = 63;
    if (tmp.initStr[0] > 63) tmp.initStr[0] = 63;
    if (tmp.dialCmd[0] > 31) tmp.dialCmd[0] = 31;

    if (tmp.internet.host[0] > 127 || tmp.internet.port[0] > 5 ||
        tmp.internet.prefix[0] > 31) tmp.internet = s->internet;
    *s = tmp;
    return noErr;
}

OSErr settings_save(const Settings *s, short vRefNum)
{
    short ref;
    long count;
    OSErr err;

    err = Create(kSettingsName, vRefNum, 'MOnl', 'pref');
    if (err != noErr && err != dupFNErr) return err;

    err = mac_open_file(kSettingsName, vRefNum, &ref);
    if (err != noErr) return err;

    count = sizeof(Settings);
    err = FSWrite(ref, &count, (Ptr)s);
    if (err == noErr) err = SetEOF(ref, sizeof(Settings));
    FSClose(ref);
    FlushVol(nil, vRefNum);
    return err;
}

const unsigned char *settings_baud_name(short baud)
{
    switch (baud) {
    case kBaud300:   return (const unsigned char *)"\p300";
    case kBaud1200:  return (const unsigned char *)"\p1200";
    case kBaud2400:  return (const unsigned char *)"\p2400";
    case kBaud4800:  return (const unsigned char *)"\p4800";
    case kBaud9600:  return (const unsigned char *)"\p9600";
    case kBaud19200: return (const unsigned char *)"\p19200";
    }
    return (const unsigned char *)"\p?";
}
