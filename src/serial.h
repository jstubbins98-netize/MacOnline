/*
 * serial.h - MacOnline! serial port access through the Serial Driver
 */
#ifndef MACONLINE_SERIAL_H
#define MACONLINE_SERIAL_H

#include "settings.h"

OSErr   serial_open(const Settings *s);
void    serial_close(void);
Boolean serial_is_open(void);

/* Read whatever is waiting (never blocks). Returns bytes read. */
long    serial_read(unsigned char *buf, long max);

/* Write bytes (synchronous; fine at modem speeds). */
OSErr   serial_write(const unsigned char *buf, long len);

/* Send a break signal of about a quarter second. */
void    serial_break(void);

#endif
