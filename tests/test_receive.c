/* Run the Mac receive loop with a simulated serial driver and file manager. */
#include "../src/receive.h"
#include "../src/serial.h"
#include "../src/xmodem.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static unsigned char stream[40000], disk[40000], replies[512];
static long len, pos, saved, sent, progress, delay, cancel, full, exists, deleted, closed;
static unsigned long ticks;
static SFReply file;
static OSErr err;
static void reset(void)
{
    len=pos=saved=sent=progress=delay=cancel=full=exists=deleted=closed=ticks=0;
}
static void packet(int seq, int size, int crc, int bad)
{
    int i,j;
    unsigned long sum=0;
    stream[len++]=size==128?1:2;
    stream[len++]=seq;
    stream[len++]=255-seq;
    for (i=0; i<size; ++i) {
        unsigned char b=(unsigned char)(i+seq);
        stream[len++]=b;
        if (!crc) sum+=b;
        else for(j=128;j;j>>=1) {
            int feedback=((sum&32768)!=0) != ((b&j)!=0);
            sum=(sum*2)&65535;
            if (feedback) sum^=4129;
        }
    }
    if (crc) stream[len++]=sum>>8;
    stream[len++]=sum^bad;
}
void SystemTask(void) { ++ticks; }
unsigned long TickCount(void) { return ticks; }
Boolean GetNextEvent(short mask,EventRecord *e)
{
    if (!cancel) return 0;
    e->message='.'; e->modifiers=cmdKey; return 1;
}
long serial_read(unsigned char *buf,long max)
{
    long n=len-pos;
    if (sent<delay) return 0;
    if (n>max) n=max;
    if (n>17) n=17;
    memcpy(buf,stream+pos,n); pos+=n; return n;
}
OSErr serial_write(const unsigned char *buf,long n)
{
    assert(sent+n <= (long)sizeof replies);
    memcpy(replies+sent,buf,n); sent+=n; return 0;
}
OSErr Create(ConstStr255Param name,short vol,OSType creator,OSType type)
{ return exists ? dupFNErr : 0; }
OSErr FSOpen(ConstStr255Param name,short vol,short *ref) { *ref=1; return 0; }
OSErr FSWrite(short ref,long *n,const void *buf)
{
    if (full) { --*n; return 0; }
    memcpy(disk+saved,buf,*n); saved+=*n; return 0;
}
OSErr FSClose(short ref) { closed=1; return 0; }
OSErr FlushVol(ConstStr255Param name,short vol) { return 0; }
OSErr FSDelete(ConstStr255Param name,short vol) { assert(!exists && closed); deleted=1; return 0; }
static void show(long n) { assert(n==saved); progress=n; }
static const char *run(long size) { return receive_file(&file,size,show,&err); }
int main(void)
{
    int i;
    reset(); packet(1,1024,1,1); packet(1,1024,1,0); packet(1,1024,1,0);
    packet(2,128,1,0); stream[len++]=4;
    assert(!run(1050) && saved==1050 && progress==1050 && closed && !deleted);
    assert(sent==6 && !memcmp(replies,"C\025\006\006\006\006",6));
    for (i=0;i<1050;i++) assert(disk[i]==(unsigned char)(i+(i<1024?1:2)));
    reset(); delay=4; packet(1,128,0,0); stream[len++]=4;
    assert(!run(-1) && saved==128 && !memcmp(replies,"CCC\025",4));
    reset(); for (i=1;i<=257;i++) packet(i&255,128,1,0);
    stream[len++]=4; assert(!run(-1) && saved==257*128);
    reset(); exists=1; assert(run(-1) && !deleted && !sent);
    reset(); cancel=1; assert(run(-1) && deleted && replies[1]==24);
    reset(); stream[len++]=24; stream[len++]=24; assert(run(-1) && deleted);
    reset(); full=1; packet(1,128,1,0); assert(run(-1) && deleted && replies[1]==24);
    reset(); assert(run(-1) && deleted && ticks>=1800);
    reset(); stream[len++]=4; assert(run(55) && deleted);
    reset(); packet(1,128,1,0); packet(2,128,1,0); assert(run(12) && deleted);
    reset(); stream[len++]=4; assert(!run(0) && closed && !deleted);
    puts("XMODEM file receive, CRC, checksum, retries, wrap, size, cancellation and disk checks passed");
    return 0;
}
