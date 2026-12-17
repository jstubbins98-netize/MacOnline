/* Minimal stand-ins for the Macintosh Toolbox headers, used only to
   syntax- and type-check MacOnline! on a modern host compiler.
   They declare the routines with the Universal Interfaces signatures. */
#ifndef MACSTUBS_H
#define MACSTUBS_H
typedef unsigned char Boolean; enum { false = 0, true = 1 };
typedef short OSErr; typedef char *Ptr; typedef Ptr *Handle;
typedef unsigned long ResType; typedef unsigned long OSType;
typedef unsigned char Str255[256], Str63[64], Str31[32];
typedef unsigned char *StringPtr; typedef const unsigned char *ConstStr255Param;
typedef struct { short v, h; } Point;
typedef struct { short top, left, bottom, right; } Rect;
typedef struct { unsigned char pat[8]; } Pattern;
typedef struct Region { short rgnSize; Rect rgnBBox; } Region, *RgnPtr, **RgnHandle;
typedef struct GrafPort { short device; Rect portRect; } GrafPort, *GrafPtr;
typedef GrafPtr WindowPtr; typedef WindowPtr DialogPtr;
typedef struct WindowRecord { GrafPort port; short windowKind; RgnHandle updateRgn; } WindowRecord, *WindowPeek;
typedef struct { short ascent, descent, widMax, leading; } FontInfo;
typedef struct { unsigned short what; unsigned long message; unsigned long when; Point where; unsigned short modifiers; } EventRecord;
typedef struct MenuInfo { short menuID; } **MenuHandle;
typedef struct ControlRecord { short x; } **ControlHandle;
typedef struct { Boolean good; Boolean copy; OSType fType; short vRefNum; short version; Str63 fName; } SFReply;
typedef struct { unsigned char fXOn, fCTS, xOn, xOff, errs, evts, fInX, fDTR; } SerShk;
typedef void *ModalFilterUPP; typedef void *DlgHookUPP;
typedef struct { char *a; GrafPtr thePort; Pattern white, black, gray, ltGray, dkGray; struct { Ptr baseAddr; short rowBytes; Rect bounds; } screenBits; } QDGlobals;
extern QDGlobals qd;
enum { noErr = 0, eofErr = -39, dupFNErr = -48, notOpenErr = -28, memFullErr = -108 };
enum { everyEvent = -1, mouseDown = 1, keyDown = 3, autoKey = 5, updateEvt = 6, diskEvt = 7, activateEvt = 8 };
enum { charCodeMask = 0xFF, cmdKey = 256, shiftKey = 512, activeFlag = 1 };
enum { inMenuBar = 1, inSysWindow = 2, inContent = 3, inDrag = 4 };
enum { srcOr = 1, srcBic = 3, patCopy = 8, patBic = 11, noGrowDocProc = 4 };
enum { baud300 = 380, baud1200 = 94, baud2400 = 46, baud4800 = 22, baud9600 = 10, baud19200 = 4,
       data7 = 1024, data8 = 3072, noParity = 8192, evenParity = 12288, stop10 = 16384 };
void InitGraf(void *); void InitFonts(void); void InitWindows(void); void InitMenus(void);
void TEInit(void); void InitDialogs(void *); void InitCursor(void); void FlushEvents(short, short);
void MaxApplZone(void); void MoreMasters(void);
Ptr NewPtr(long); void DisposePtr(Ptr); Handle NewHandle(long); void DisposeHandle(Handle);
void HLock(Handle); void HUnlock(Handle);
unsigned long TickCount(void); void Delay(long, unsigned long *); void SysBeep(short);
void SystemTask(void); Boolean GetNextEvent(short, EventRecord *);
Boolean SystemEdit(short); void SystemClick(const EventRecord *, WindowPtr); short OpenDeskAcc(ConstStr255Param);
WindowPtr NewWindow(void *, const Rect *, ConstStr255Param, Boolean, short, WindowPtr, Boolean, long);
void ShowWindow(WindowPtr); void SelectWindow(WindowPtr); void MoveWindow(WindowPtr, short, short, Boolean);
void SizeWindow(WindowPtr, short, short, Boolean); WindowPtr FrontWindow(void);
short FindWindow(Point, WindowPtr *); void DragWindow(WindowPtr, Point, const Rect *);
void BeginUpdate(WindowPtr); void EndUpdate(WindowPtr);
void SetPort(GrafPtr); void GetPort(GrafPtr *);
void TextFont(short); void TextSize(short); void TextMode(short); void GetFontInfo(FontInfo *); short CharWidth(short);
void SetRect(Rect *, short, short, short, short); void InsetRect(Rect *, short, short);
void EraseRect(const Rect *); void PaintRect(const Rect *); void InvertRect(const Rect *);
void FillRect(const Rect *, const Pattern *); void FrameRoundRect(const Rect *, short, short);
void MoveTo(short, short); void LineTo(short, short); void PenNormal(void); void PenMode(short); void PenSize(short, short);
void DrawText(const void *, short, short); void DrawString(ConstStr255Param);
RgnHandle NewRgn(void); void DisposeRgn(RgnHandle); Boolean EmptyRgn(RgnHandle);
void ScrollRect(const Rect *, short, short, RgnHandle);
MenuHandle GetMenu(short); void AppendResMenu(MenuHandle, ResType); void InsertMenu(MenuHandle, short);
void DrawMenuBar(void); void EnableItem(MenuHandle, short); void DisableItem(MenuHandle, short);
long MenuSelect(Point); long MenuKey(short); void HiliteMenu(short);
void GetMenuItemText(MenuHandle, short, Str255);
short HiWord(long); short LoWord(long);
DialogPtr GetNewDialog(short, void *, WindowPtr); void DisposeDialog(DialogPtr);
void ModalDialog(ModalFilterUPP, short *); void DrawDialog(DialogPtr);
void GetDialogItem(DialogPtr, short, short *, Handle *, Rect *);
void GetDialogItemText(Handle, Str255); void SetDialogItemText(Handle, ConstStr255Param);
void SelectDialogItemText(DialogPtr, short, short, short);
void ParamText(ConstStr255Param, ConstStr255Param, ConstStr255Param, ConstStr255Param);
short Alert(short, ModalFilterUPP); short StopAlert(short, ModalFilterUPP);
void SetControlValue(ControlHandle, short); short GetControlValue(ControlHandle);
OSErr OpenDriver(ConstStr255Param, short *); OSErr CloseDriver(short); OSErr KillIO(short);
OSErr SerReset(short, short); OSErr SerSetBuf(short, Ptr, short); OSErr SerHShake(short, const SerShk *);
OSErr SerGetBuf(short, long *); OSErr SerSetBrk(short); OSErr SerClrBrk(short);
OSErr FSOpen(ConstStr255Param, short, short *); OSErr FSRead(short, long *, void *);
OSErr FSWrite(short, long *, const void *); OSErr FSClose(short); OSErr SetEOF(short, long);
OSErr Create(ConstStr255Param, short, OSType, OSType); OSErr GetVol(StringPtr, short *);
OSErr FlushVol(ConstStr255Param, short);
void SFPutFile(Point, ConstStr255Param, ConstStr255Param, DlgHookUPP, SFReply *);
long ZeroScrap(void); long PutScrap(long, ResType, const void *); long GetScrap(Handle, ResType, long *);
void DILoad(void); void DIUnload(void); short DIBadMount(Point, long);
#endif
