#include "xmodem.h"

int xm_init(XReceiver *x, long size)
{
    x->next = x->crc = 1;
    x->block = x->used = x->started = x->received = x->cancel = x->retries = 0;
    x->size = size;
    x->bytes = 0;
    return XM_C;
}

static int retry(XReceiver *x)
{
    x->block = x->used = x->cancel = 0;
    if (++x->retries >= 10) return XM_LIMIT;
    if (!x->started && x->retries >= 3) x->crc = 0;
    return !x->started && x->crc ? XM_C : XM_NAK;
}

int xm_timeout(XReceiver *x) { return retry(x); }

static int valid(XReceiver *x)
{
    unsigned short sum = 0, i;
    unsigned char *p = x->packet + 2;
    int bit;
    if ((x->packet[0] ^ x->packet[1]) != 255) return 0;
    for (i=0; i<x->block; ++i) {
        if (!x->crc) sum += p[i];
        else {
            sum ^= (unsigned short)p[i] << 8;
            for (bit=0; bit<8; ++bit)
                sum = (sum << 1) ^ ((sum & 0x8000) ? 0x1021 : 0);
        }
    }
    if (!x->crc) return (unsigned char)sum == p[i];
    return (sum >> 8) == p[i] && (sum & 255) == p[i+1];
}

int xm_input(XReceiver *x, unsigned char c)
{
    if (!x->block) {
        if (c == 24 && x->cancel) return XM_CANCEL;
        x->cancel = c == 24;
        if (c == 4) return x->size < 0 || x->size == x->bytes ? XM_END : XM_SIZE;
        if (c != 1 && c != 2) return XM_NONE;
        x->block = c == 1 ? 128 : 1024;
        x->started = 1;
        x->used = 0;
        return XM_NONE;
    }
    x->packet[x->used++] = c;
    if (x->used < x->block + (x->crc ? 4 : 3)) return XM_NONE;
    if (!valid(x)) return retry(x);
    x->write_size = x->block;
    x->block = 0;
    if (x->received && x->packet[0] == (unsigned char)(x->next-1))
        return ++x->retries >= 10 ? XM_LIMIT : XM_ACK;
    if (x->packet[0] != x->next) return retry(x);
    if (x->size >= 0) {
        long left = x->size - x->bytes;
        if (left <= 0) return XM_SIZE;
        if (left < x->write_size) x->write_size = (unsigned short)left;
    }
    x->bytes += x->write_size;
    x->next++;
    x->received = 1;
    x->retries = 0;
    return XM_BLOCK;
}
