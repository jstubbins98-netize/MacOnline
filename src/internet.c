#include "internet.h"

/* The serial modem does DNS, TCP and (when configured) Telnet negotiation. */
static int valid_host(const unsigned char *s)
{
    int i, label = 0, dots = 0, numeric = 1, octet = 0, ip = 1;
    if (!s[0] || s[0] > 127) return 0;
    for (i = 1; i <= s[0]; ++i) {
        int c = s[i];
        if (c == '.') {
            if (!label || s[i-1] == '-') return 0;
            ++dots;
            label = octet = 0;
            continue;
        }
        if (++label > 63) return 0;
        if (c >= '0' && c <= '9') {
            if (label <= 3) octet = octet * 10 + c - '0';
            if (label > 3 || octet > 255) ip = 0;
        } else {
            numeric = 0;
            if (c == '-' && label > 1) continue;
            if (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z')) return 0;
        }
    }
    return label && s[s[0]] != '-' && (!numeric || (ip && dots == 3));
}

const char *internet_command(const InternetDial *d, unsigned char cmd[256])
{
    long port = 0;
    int i, n = 0;
    if (!valid_host(d->host))
        return "Enter a host name or IPv4 address without a scheme, path or port.";
    if (d->port[0] <= 5) {
        for (i = 1; i <= d->port[0]; ++i) {
            int c = d->port[i];
            if (c < '0' || c > '9') return "Use digits only for the TCP port.";
            port = port * 10 + c - '0';
        }
    }
    if (port < 1 || port > 65535) return "Enter a TCP port from 1 to 65535.";
    if (!d->prefix[0] || d->prefix[0] > 31) return "Enter the modem dial command, such as ATDT.";
    for (i = 1; i <= d->prefix[0]; ++i) {
        if (d->prefix[i] < 32 || d->prefix[i] > 126)
            return "Use printable characters for the modem command.";
        cmd[++n] = d->prefix[i];
    }
    for (i = 1; i <= d->host[0]; ++i) cmd[++n] = d->host[i];
    cmd[++n] = ':';
    for (i = 1; i <= d->port[0]; ++i) cmd[++n] = d->port[i];
    cmd[++n] = '\r';
    cmd[0] = (unsigned char)n;
    return 0;
}
