/*
 * compat.h - Toolbox header set and routine-name compatibility
 *
 * MacOnline! is written against the Macintosh Toolbox as documented in
 * Inside Macintosh Volumes I-III (the 64K ROM of the Macintosh 128K and
 * 512K). Newer interface files renamed some routines; the macros below
 * map the names used in this program onto whichever set is available.
 *
 * Primary target: Retro68 (GCC cross compiler for 68K Macs).
 */
#ifndef MACONLINE_COMPAT_H
#define MACONLINE_COMPAT_H

#ifdef __has_include
#  if __has_include(<Multiverse.h>)
#    define MACONLINE_MULTIVERSAL 1
#  endif
#endif
#ifdef MACONLINE_MULTIVERSAL
#  include <Multiverse.h>
#else
#include <Types.h>
#include <Memory.h>
#include <Quickdraw.h>
#include <Fonts.h>
#include <Events.h>
#include <Windows.h>
#include <Menus.h>
#include <TextEdit.h>
#include <Dialogs.h>
#include <Controls.h>
#include <ToolUtils.h>
#include <OSUtils.h>
#include <Devices.h>
#include <Serial.h>
#include <Files.h>
#include <StandardFile.h>
#include <Scrap.h>
#include <Resources.h>
#include <Desk.h>
#include <DiskInit.h>
#include <Sound.h>
#endif

/* Older (Inside Macintosh I) names -> Universal Interfaces names.
   Define MACONLINE_OLD_NAMES when building with THINK C 4/5 headers. */
#ifdef MACONLINE_OLD_NAMES
#  define GetDialogItem       GetDItem
#  define SetDialogItem       SetDItem
#  define GetDialogItemText   GetIText
#  define SetDialogItemText   SetIText
#  define SelectDialogItemText SelIText
#  define GetMenuItemText     GetItem
#  define AppendResMenu       AddResMenu
#  define SetControlValue     SetCtlValue
#  define GetControlValue     GetCtlValue
#  define QD(x)               (x)
#else
#  define QD(x)               (qd.x)
#endif

#ifndef nil
#  define nil 0L
#endif

/* Multiversal FSOpen first tries HFSDispatch (A060), which traps on
   the original ROM instead of reporting an unsupported selector. */
#ifdef MACONLINE_MULTIVERSAL
static inline OSErr mac_open_file(const unsigned char *name, short volume, short *ref)
{
    ParamBlockRec pb = {0};
    OSErr err;
    pb.ioParam.ioNamePtr = (StringPtr)name;
    pb.ioParam.ioVRefNum = volume;
    pb.ioParam.ioPermssn = fsCurPerm;
    err = PBOpenSync(&pb);
    if (err == noErr) *ref = pb.ioParam.ioRefNum;
    return err;
}
#else
#define mac_open_file FSOpen
#endif

/* Pascal string helpers (no Standard C library needed) */
#define PLEN(s) ((s)[0])

#endif
