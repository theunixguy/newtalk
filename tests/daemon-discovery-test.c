/*
 * NewTalk daemon discovery regression tests.
 * No network traffic is generated.
 */

#include <assert.h>
#include <stdio.h>
#include "../ytalk/src/socket.c"

int
main(void)
{
    unsigned char reply[25] = {0};
    u_short family = htons(AF_INET);
    u_short port = htons(62001);

    ntalk = 1;
    otalk = 2;

    /* Valid NTALK NOT_HERE response. */
    reply[0] = TALK_VERSION;
    reply[1] = LOOK_UP;
    reply[2] = 1;
    assert(valid_discovery_reply(ntalk, reply, 24));
    puts("PASS: Valid NTALK discovery");

    /* Exact incompatible response observed during Docker testing. */
    memset(reply, 0, sizeof(reply));
    reply[0] = 1;
    reply[1] = 0;
    reply[2] = 5;
    assert(!valid_discovery_reply(otalk, reply, 24));
    assert(!valid_discovery_reply(ntalk, reply, 24));
    puts("PASS: Incompatible daemon response rejected");

    /* Genuine legacy NOT_HERE response. */
    memset(reply, 0, sizeof(reply));
    reply[0] = LOOK_UP;
    reply[1] = 1;
    assert(valid_discovery_reply(otalk, reply, 24));
    assert(valid_discovery_reply(otalk, reply, 22));
    puts("PASS: Legacy discovery response formats");

    /* Genuine successful legacy lookup with aligned address. */
    reply[1] = 0;
    memcpy(reply + 8, &family, sizeof(family));
    memcpy(reply + 10, &port, sizeof(port));
    assert(valid_discovery_reply(otalk, reply, 24));
    puts("PASS: Aligned legacy lookup");

    /* Legacy lookup without alignment padding. */
    memset(reply + 2, 0, sizeof(reply) - 2);
    memcpy(reply + 6, &family, sizeof(family));
    memcpy(reply + 8, &port, sizeof(port));
    assert(valid_discovery_reply(otalk, reply, 22));
    puts("PASS: Unpadded legacy lookup");

    /* Invalid packet sizes. */
    assert(!valid_discovery_reply(otalk, reply, 0));
    assert(!valid_discovery_reply(otalk, reply, 1));
    assert(!valid_discovery_reply(otalk, reply, 25));
    puts("PASS: Invalid response lengths rejected");

    /* Invalid answer code. */
    reply[1] = 255;
    assert(!valid_discovery_reply(otalk, reply, 24));
    puts("PASS: Invalid response answer rejected");

    puts("=== All daemon discovery tests passed ===");
    return 0;
}
