#ifndef MACONLINE_XMODEM_H
#define MACONLINE_XMODEM_H
/* The caller writes XM_BLOCK before sending ACK, and closes before ACKing EOT. */
enum { XM_NONE=0, XM_ACK=6, XM_NAK=21, XM_C='C', XM_BLOCK=256,
       XM_END, XM_CANCEL, XM_LIMIT, XM_SIZE };
typedef struct {
    unsigned char packet[1028];
    unsigned short used, block, write_size;
    unsigned char next, crc, retries, cancel, started, received;
    long size, bytes;
} XReceiver;
int xm_init(XReceiver *x, long size);
int xm_input(XReceiver *x, unsigned char c);
int xm_timeout(XReceiver *x);
#endif
