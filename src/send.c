/* MacBinary II over 128-byte XMODEM-CRC. Only one packet lives in RAM. */
#include "send.h"
#include "serial.h"
#include "xmodem.h"
#include <string.h>

static unsigned char xFrame[133];
static unsigned char seq;
static long sent;

static unsigned short crc16(const unsigned char *data, short len)
{
    unsigned short sum=0;
    short i;
    while (len--) {
        sum ^= (unsigned short)*data++ << 8;
        for (i=0; i<8; ++i) sum=(sum<<1)^((sum&0x8000)?0x1021:0);
    }
    return sum;
}

/* MacBinary fields are big-endian and several are at odd addresses. */
static void put32(unsigned char *p, unsigned long n)
{
    p[0]=n>>24; p[1]=n>>16; p[2]=n>>8; p[3]=n;
}

static int response(Boolean initial)
{
    unsigned long start=TickCount();
    unsigned char c, previous=0;
    EventRecord e;
    while (TickCount()-start < (initial?5400UL:720UL)) {
        SystemTask();
        if (GetNextEvent(1<<keyDown,&e) && (e.modifiers&cmdKey) &&
            (e.message&charCodeMask)=='.') return XM_CANCEL;
        if (serial_read(&c,1)!=1) continue;
        if (previous==24 && c==24) return XM_CANCEL;
        previous=c;
        if (initial ? c==XM_C : (c==XM_ACK || c==XM_NAK)) return c;
    }
    return XM_NONE;
}

static const char *packet(void (*progress)(long), OSErr *err)
{
    unsigned short crc=crc16(xFrame+3,128);
    int tries, reply;
    xFrame[0]=1; xFrame[1]=seq; xFrame[2]=255-seq;
    xFrame[131]=crc>>8; xFrame[132]=crc;
    for (tries=0; tries<10; ++tries) {
        *err=serial_write(xFrame,sizeof xFrame);
        if (*err) return "Could not send a block.";
        reply=response(false);
        if (reply==XM_CANCEL) return "Transfer cancelled.";
        if (reply==XM_ACK) {
            ++seq;
            sent+=128;
            progress(sent);
            return nil;
        }
    }
    return "No confirmation after repeated attempts.";
}

static const char *send_fork(const SFReply *file, Boolean resource, long size,
                             void (*progress)(long), OSErr *err)
{
    ParamBlockRec pb={0};
    const char *problem=nil;
    OSErr closeErr;
    long count, wanted;
    if (!size) return nil;
    pb.ioParam.ioNamePtr=(StringPtr)file->fName;
    pb.ioParam.ioVRefNum=file->vRefNum;
    pb.ioParam.ioPermssn=fsRdPerm;
    *err=resource ? PBOpenRFSync(&pb) : PBOpenSync(&pb);
    if (*err) return "Could not open the file for reading.";
    while (size>0) {
        wanted=count=size<128?size:128;
        memset(xFrame+3,0,128);
        *err=FSRead(pb.ioParam.ioRefNum,&count,(Ptr)(xFrame+3));
        if (*err || count!=wanted) { problem="Could not read the file."; break; }
        problem=packet(progress,err);
        if (problem) break;
        size-=count;
    }
    closeErr=FSClose(pb.ioParam.ioRefNum);
    if (!problem && closeErr) { *err=closeErr; return "Could not close the source file."; }
    return problem;
}

const char *send_file(const SFReply *file, void (*progress)(long), OSErr *err)
{
    ParamBlockRec pb={0};
    FileParam *f=&pb.fileParam;
    unsigned char *h=xFrame+3;
    unsigned short crc;
    static const unsigned char end=4, cancel[]={24,24};
    const char *problem;
    int reply;
    f->ioNamePtr=(StringPtr)file->fName;
    f->ioVRefNum=file->vRefNum;
    *err=PBGetFInfoSync(&pb);
    if (*err) return "Cannot read file information.";
    if (!file->fName[0] || file->fName[0]>63 || f->ioFlLgLen<0 || f->ioFlRLgLen<0 ||
        f->ioFlLgLen>16777215L || f->ioFlRLgLen>16777215L)
        return "File is outside MacBinary II limits.";
    memset(h,0,128);
    memcpy(h+1,file->fName,file->fName[0]+1);
    put32(h+65,f->ioFlFndrInfo.fdType);
    put32(h+69,f->ioFlFndrInfo.fdCreator);
    h[73]=(unsigned short)f->ioFlFndrInfo.fdFlags>>8;
    h[101]=f->ioFlFndrInfo.fdFlags;
    put32(h+83,f->ioFlLgLen); put32(h+87,f->ioFlRLgLen);
    put32(h+91,f->ioFlCrDat); put32(h+95,f->ioFlMdDat);
    h[122]=h[123]=129;
    crc=crc16(h,124); h[124]=crc>>8; h[125]=crc;
    seq=1; sent=0; progress(0);
    reply=response(true);
    if (reply==XM_NONE) return "No receiver. Choose Receive File in the companion.";
    if (reply==XM_CANCEL) return "Transfer cancelled.";
    problem=packet(progress,err);
    if (!problem) problem=send_fork(file,false,f->ioFlLgLen,progress,err);
    if (!problem) problem=send_fork(file,true,f->ioFlRLgLen,progress,err);
    if (problem) { serial_write(cancel,2); return problem; }
    *err=serial_write(&end,1);
    if (*err || response(false)!=XM_ACK) return "Save not confirmed. Check the companion.";
    return nil;
}
