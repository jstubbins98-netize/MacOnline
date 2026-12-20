#ifndef MACONLINE_SEND_H
#define MACONLINE_SEND_H
#include "compat.h"
const char *send_file(const SFReply *file, void (*progress)(long), OSErr *err);
#endif
