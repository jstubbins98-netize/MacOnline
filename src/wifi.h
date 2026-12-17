#ifndef MACONLINE_WIFI_H
#define MACONLINE_WIFI_H

/* Pascal string in, single CR-terminated command out. */
static int wifi_prepare(unsigned char *cmd)
{
    int i;
    if (cmd[0] < 2 || cmd[0] > 63 ||
        (cmd[1] != 'A' && cmd[1] != 'a') ||
        (cmd[2] != 'T' && cmd[2] != 't')) return 0;
    for (i = 1; i <= cmd[0]; ++i)
        if (cmd[i] < 32 || cmd[i] > 126) return 0;
    cmd[++cmd[0]] = '\r';
    return 1;
}

typedef struct { char line[5]; int n; } WifiReply;

/* Accept complete Hayes result lines only, even across driver reads. */
static int wifi_reply(WifiReply *r, unsigned char c)
{
    int n = r->n;
    char *s = r->line;
    if (c != '\r' && c != '\n') {
        if (n < 5) s[n] = c;
        if (n < 6) ++r->n;
        return 0;
    }
    r->n = 0;
    if ((n == 1 && s[0] == '0') || (n == 2 && s[0] == 'O' && s[1] == 'K')) return 1;
    if ((n == 1 && s[0] == '4') || (n == 5 && s[0] == 'E' && s[1] == 'R' &&
        s[2] == 'R' && s[3] == 'O' && s[4] == 'R')) return -1;
    return 0;
}
#endif
