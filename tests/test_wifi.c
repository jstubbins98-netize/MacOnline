#include "../src/wifi.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static int feed(WifiReply *r, const char *bytes)
{
    int result;
    while (*bytes) {
        result = wifi_reply(r, *bytes++);
        if (result) return result;
    }
    return 0;
}

int main(void)
{
    WifiReply r = {{0}, 0};
    unsigned char cmd[256] = "\011AT+CONFIG";
    assert(wifi_prepare(cmd));
    assert(cmd[0] == 10 && !memcmp(cmd+1, "AT+CONFIG\r", 10));
    assert(!wifi_prepare(cmd));
    cmd[0] = 0;
    assert(!wifi_prepare(cmd));
    memset(cmd+3, 'x', 62);
    cmd[0] = 64;
    assert(!wifi_prepare(cmd));
    cmd[0] = 63;
    assert(wifi_prepare(cmd) && cmd[64] == '\r');
    assert(!feed(&r, "AT\r\nNOT OK\r\nO"));
    assert(feed(&r, "K\r\n") == 1);
    assert(feed(&r, "ERROR\r") == -1);
    assert(feed(&r, "0\r") == 1);
    assert(feed(&r, "4\r") == -1);
    puts("Wi-Fi command and modem reply checks passed");
    return 0;
}
