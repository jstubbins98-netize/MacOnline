/* Host integration harness: replace Toolbox file and serial calls, not the sender. */
#include "../src/send.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <poll.h>
#include <assert.h>
static FILE *forks[2];
static long length(int which)
{
    fseek(forks[which],0,SEEK_END);
    return ftell(forks[which]);
}
OSErr PBGetFInfoSync(ParamBlockRec *p)
{
    FileParam *f=&p->fileParam;
    f->ioFlLgLen=length(0); f->ioFlRLgLen=length(1);
    f->ioFlFndrInfo.fdType=0x54455854; f->ioFlFndrInfo.fdCreator=0x74747874;
    return 0;
}
OSErr PBOpenSync(ParamBlockRec *p) { rewind(forks[0]); p->ioParam.ioRefNum=0; return 0; }
OSErr PBOpenRFSync(ParamBlockRec *p) { rewind(forks[1]); p->ioParam.ioRefNum=1; return 0; }
OSErr FSRead(short ref,long *count,void *buf)
{
    *count=fread(buf,1,*count,forks[ref]); return 0;
}
OSErr FSClose(short ref) { return fclose(forks[ref]); }
long serial_read(unsigned char *buf,long n)
{
    struct pollfd in={0,POLLIN,0};
    return poll(&in,1,10)>0 ? read(0,buf,n) : 0;
}
OSErr serial_write(const unsigned char *p,long n) { return write(1,p,n)==n?0:-1; }
unsigned long TickCount(void) { return time(NULL)*60UL; }
void SystemTask(void) {}
Boolean GetNextEvent(short mask,EventRecord *e) { return 0; }
static void show(long n) { assert(n%128==0); }
int main(int argc, char **argv)
{
    SFReply file={0};
    OSErr err;
    const char *msg;
    assert(argc==3);
    forks[0]=fopen(argv[1],"rb"); forks[1]=fopen(argv[2],"rb");
    assert(forks[0] && forks[1]);
    file.fName[0]=1; file.fName[1]='X';
    msg=send_file(&file,show,&err);
    if (msg) { fprintf(stderr,"%s\n",msg); return 1; }
    return 0;
}
