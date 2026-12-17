#include "../src/internet.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void put(unsigned char *s, const char *text)
{
    s[0] = (unsigned char)strlen(text);
    memcpy(s + 1, text, s[0]);
}

int main(void)
{
    InternetDial d;
    unsigned char cmd[256];
    const char *badHosts[] = {"", "http://bbs.org", "bbs.org:23", "bbs.org/path",
        "no spaces", "bbs..org", "-bad", "bad-", "1.2.3.999", "bbs\rATZ"};
    const char *badPorts[] = {"", "0", "65536", "-1", "1b", "12\r"};
    unsigned i;
    const char *expected = "ATDTbbs.example.org:2323\r";
    put(d.host, "bbs.example.org");
    put(d.port, "2323");
    put(d.prefix, "ATDT");
    assert(!internet_command(&d, cmd));
    assert(cmd[0] == strlen(expected) && !memcmp(cmd + 1, expected, cmd[0]));
    put(d.host, "192.0.2.5");
    put(d.port, "23");
    put(d.prefix, "ATD");
    expected = "ATD192.0.2.5:23\r";
    assert(!internet_command(&d, cmd));
    assert(cmd[0] == strlen(expected) && !memcmp(cmd + 1, expected, cmd[0]));
    put(d.port, "1");
    assert(!internet_command(&d, cmd));
    put(d.port, "65535");
    assert(!internet_command(&d, cmd));
    for (i = 0; i < sizeof badHosts / sizeof *badHosts; ++i) {
        put(d.host, badHosts[i]);
        assert(internet_command(&d, cmd));
    }
    put(d.host, "bbs.example.org");
    for (i = 0; i < sizeof badPorts / sizeof *badPorts; ++i) {
        put(d.port, badPorts[i]);
        assert(internet_command(&d, cmd));
    }
    put(d.port, "23");
    put(d.prefix, "ATD\r");
    assert(internet_command(&d, cmd));
    puts("Internet dial command and input validation passed");
    return 0;
}
