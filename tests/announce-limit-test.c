/*
 * Unit tests for announcement rate limiting.
 * No network traffic or terminal notifications are generated.
 */

#include <assert.h>
#include <stdio.h>

#include "../netkit-ntalk/talkd/process.c"

static int
attempt(unsigned int source, unsigned int recipient)
{
    CTL_MSG msg;

    memset(&msg, 0, sizeof(msg));
    msg.ctl_addr.ta_addr = htonl(source);

    snprintf(msg.r_name, sizeof(msg.r_name),
             "user%u", recipient);

    return allow_announce(&msg);
}

int
main(void)
{
    unsigned int i;

    /* Source limit. */
    announce_window_started = 0;

    for (i = 0; i < ANNOUNCE_SOURCE_LIMIT; i++)
        assert(attempt(1, 1));

    assert(!attempt(1, 2));
    assert(attempt(2, 1));

    puts("PASS: Per-source notification limit");

    /* Recipient limit. */
    announce_window_started = 0;

    for (i = 0; i < ANNOUNCE_RECIPIENT_LIMIT; i++)
        assert(attempt(1 + i / ANNOUNCE_SOURCE_LIMIT, 1));

    assert(!attempt(3, 1));
    assert(attempt(3, 2));

    puts("PASS: Per-recipient notification limit");

    /* Global limit. */
    announce_window_started = 0;

    for (i = 0; i < ANNOUNCE_GLOBAL_LIMIT; i++)
        assert(attempt(1 + i / 6, 1 + i / 6));

    assert(!attempt(11, 11));

    puts("PASS: Global notification limit");

    /* Simulate expiration of the current time window. */
    announce_window_start -= ANNOUNCE_WINDOW;

    assert(attempt(1, 1));
    assert(announce_count == 1);

    puts("PASS: Notification window reset");
    puts("=== All announcement rate-limit tests passed ===");

    return 0;
}
