#include "receive.h"
#include "serial.h"
#include "xmodem.h"

static XReceiver rx;
static unsigned char input[128];

static OSErr discard(const SFReply *file)
{
#ifdef MACONLINE_MULTIVERSAL
    ParamBlockRec pb = {0};
    pb.ioParam.ioNamePtr = (StringPtr)file->fName;
    pb.ioParam.ioVRefNum = file->vRefNum;
    return PBDeleteSync(&pb);
#else
    return FSDelete(file->fName, file->vRefNum);
#endif
}

static const char *transfer(short ref, long size, void (*progress)(long), OSErr *error)
{
    EventRecord e;
    unsigned long last = TickCount();
    long pos=0, n=0, count;
    int action = xm_init(&rx, size);
    unsigned char response;
    for (;;) {
        if (action == XM_CANCEL) return "The sender cancelled the transfer.";
        if (action == XM_SIZE) return "The transfer did not match the size supplied.";
        if (action == XM_LIMIT) return "XMODEM timed out or received too many bad blocks.";
        if (action == XM_END) return nil;
        if (action == XM_BLOCK) {
            count = rx.write_size;
            *error = FSWrite(ref, &count, (Ptr)(rx.packet+2));
            if (*error || count != rx.write_size) return "Could not write the file. Check disk space.";
            progress(rx.bytes);
            action = XM_ACK;
        }
        if (action) {
            response = (unsigned char)action;
            *error = serial_write(&response, 1);
            if (*error) return "Could not reply to the sender.";
            last = TickCount();
        }
        if (pos == n) {
            SystemTask();
            if (GetNextEvent(1 << keyDown, &e) && (e.modifiers & cmdKey) &&
                (e.message & charCodeMask) == '.') return "Transfer cancelled.";
            pos = 0;
            n = serial_read(input, sizeof input);
        }
        if (pos < n) {
            action = xm_input(&rx, input[pos++]);
            if (rx.block) last = TickCount();
        } else action = XM_NONE;
        if (!action && TickCount()-last >= (rx.started ? 600UL : 180UL))
            action = xm_timeout(&rx);
    }
}

const char *receive_file(const SFReply *file, long size, void (*progress)(long), OSErr *error)
{
    short ref;
    const char *message;
    OSErr closeErr;
    static const unsigned char ack = XM_ACK, cancel[] = {24,24};
    *error = Create(file->fName, file->vRefNum, 0x3F3F3F3FL, 'BINA');
    if (*error == dupFNErr) { *error=0; return "File exists. Choose a new name to receive a file."; }
    if (*error) return "Could not create the file.";
    *error = mac_open_file(file->fName, file->vRefNum, &ref);
    if (*error) message = "Could not open the new file.";
    else {
        progress(0);
        message = transfer(ref, size, progress, error);
        closeErr = FSClose(ref);
        if (!message && closeErr) { message = "Could not close the file."; *error = closeErr; }
    }
    if (!message) {
        *error = FlushVol(nil, file->vRefNum);
        if (*error) message = "Could not finish saving the file.";
    }
    if (message) {
        serial_write(cancel, 2);
        if (discard(file) != noErr) return "Transfer failed. An incomplete file may remain.";
        FlushVol(nil, file->vRefNum);
        return message;
    }
    *error = serial_write(&ack, 1);
    return *error ? "File saved, but the final reply failed." : nil;
}
