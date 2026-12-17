/*
 * capture.h - save incoming text to a file
 */
#ifndef MACONLINE_CAPTURE_H
#define MACONLINE_CAPTURE_H

#include "compat.h"

/* Ask for a file name and start capturing. Returns noErr, or 1 if the user
   cancelled, or a File Manager error. */
OSErr   capture_start(void);
void    capture_stop(void);
Boolean capture_active(void);
void    capture_putc(unsigned char c);
const unsigned char *capture_name(void);

#endif
