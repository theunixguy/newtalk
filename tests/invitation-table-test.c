/*
 * Unit tests for invitation table resource limits.
 * No network traffic is generated.
 */

#include <assert.h>
#include "../netkit-ntalk/talkd/table.c"

int
main(void)
{
    CTL_MSG msg = {0};
    CTL_RESPONSE response = {0};
    CTL_MSG *existing;
    unsigned int i, first_id = 0;

    msg.type = LEAVE_INVITE;
    strcpy(msg.l_name, "caller");
    strcpy(msg.r_name, "callee");

    /* Fill the table to its configured capacity. */
    for (i = 0; i < MAX_INVITATIONS; i++) {
        msg.pid = i + 1;
        insert_table(&msg, &response);
        assert(response.answer == SUCCESS);

        if (i == 0)
            first_id = msg.id_num;
    }

    assert(table_count == MAX_INVITATIONS);
    puts("PASS: Table accepts configured capacity");

    /* Additional invitations must be refused. */
    msg.pid = MAX_INVITATIONS + 1;
    insert_table(&msg, &response);

    assert(response.answer == FAILED);
    assert(response.id_num == 0);
    assert(table_count == MAX_INVITATIONS);
    puts("PASS: Table rejects additional invitations");

    /* Existing invitations must survive. */
    msg.pid = 1;
    existing = find_request(&msg);

    assert(existing != NULL);
    assert(existing->id_num == first_id);
    puts("PASS: Existing invitation preserved");

    /* Deletion must free a slot. */
    assert(delete_invite(first_id) == SUCCESS);
    assert(table_count == MAX_INVITATIONS - 1);

    msg.pid = MAX_INVITATIONS + 1;
    insert_table(&msg, &response);

    assert(response.answer == SUCCESS);
    assert(table_count == MAX_INVITATIONS);
    puts("PASS: Deleted invitation releases capacity");

    /* Simulate expiration of one entry. */
    table->time = time(NULL) - MAX_LIFE - 1;

    msg.pid = MAX_INVITATIONS + 2;
    insert_table(&msg, &response);

    assert(response.answer == SUCCESS);
    assert(table_count == MAX_INVITATIONS);
    puts("PASS: Expired invitation releases capacity");

    /* Clean up the complete table. */
    while (table != NULL)
        deleteit(table);

    assert(table_count == 0);
    puts("PASS: Table accounting returns to zero");

    puts("=== All invitation table tests passed ===");

    return 0;
}
