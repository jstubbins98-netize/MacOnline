#ifndef MACONLINE_INTERNET_H
#define MACONLINE_INTERNET_H

/* Length-prefixed strings, shared by the classic Mac UI and host tests. */
typedef struct InternetDial {
    unsigned char host[128];
    unsigned char port[6];
    unsigned char prefix[32];
} InternetDial;

/* Return an error message or write a Pascal string including the final CR. */
const char *internet_command(const InternetDial *dial, unsigned char command[256]);
#endif
