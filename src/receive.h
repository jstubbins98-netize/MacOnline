#ifndef MACONLINE_RECEIVE_H
#define MACONLINE_RECEIVE_H
#include "compat.h"
/* Returns an error message, or nil on success. */
const char *receive_file(const SFReply *file, long size, void (*progress)(long), OSErr *error);
#endif
