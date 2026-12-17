/*
 * NewTalk UDP transaction regression tests.
 * Uses disposable loopback UDP sockets.
 */

#include <assert.h>
#include <sys/wait.h>
#include "../ytalk/src/socket.c"

yuser *me;
char errstr[MAXERR];

static int reported_error;

void
show_error(char *message)
{
    reported_error = errno;
    printf("Reported error: %s\n", message);
}

int
main(void)
{
    yuser local_user = {0};
    struct sockaddr_in server = {0}, peer;
    struct timespec start, finish;
    socklen_t len;
    CTL_RESPONSE42 reply = {0};
    unsigned char buf[256];
    int fd, status, count = 0;
    pid_t child;
    double elapsed;

    alarm(30);

    me = &local_user;
    me->host_addr = htonl(INADDR_LOOPBACK);

    ntalk = 1;
    otalk = 2;

    fd = socket(AF_INET, SOCK_DGRAM, 0);
    assert(fd >= 0);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    assert(bind(fd, (struct sockaddr *)&server,
                sizeof(server)) == 0);

    len = sizeof(server);
    assert(getsockname(fd, (struct sockaddr *)&server,
                       &len) == 0);

    talkd[ntalk].fd = socket(AF_INET, SOCK_DGRAM, 0);
    assert(talkd[ntalk].fd >= 0);

    talkd[ntalk].port = server.sin_port;
    talkd[ntalk].mptr = &nmsg;
    talkd[ntalk].mlen = sizeof(nmsg);
    talkd[ntalk].rptr = &nrsp;
    talkd[ntalk].rlen = sizeof(nrsp);

    nmsg.type = LOOK_UP;

    /* First test: wrong response type, then a valid response. */
    child = fork();
    assert(child >= 0);

    if (child == 0) {
        len = sizeof(peer);
        assert(recvfrom(fd, buf, sizeof(buf), 0,
                        (struct sockaddr *)&peer, &len) > 0);

        reply.vers = TALK_VERSION;
        reply.type = ANNOUNCE;
        reply.answer = 1;

        assert(sendto(fd, &reply, sizeof(reply), 0,
                      (struct sockaddr *)&peer, len)
               == sizeof(reply));

        reply.type = LOOK_UP;

        assert(sendto(fd, &reply, sizeof(reply), 0,
                      (struct sockaddr *)&peer, len)
               == sizeof(reply));

        _exit(0);
    }

    assert(sendit(me->host_addr, ntalk) == 0);
    assert(nrsp.type == LOOK_UP);
    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);

    puts("PASS: Unexpected response ignored, valid response accepted");

    /* Second test: server socket exists, but nobody replies. */
    puts("Testing nonresponding daemon (approximately 15 seconds)...");
    fflush(stdout);

    assert(clock_gettime(CLOCK_MONOTONIC, &start) == 0);
    assert(sendit(me->host_addr, ntalk) == -1);
    assert(clock_gettime(CLOCK_MONOTONIC, &finish) == 0);

    elapsed = (finish.tv_sec - start.tv_sec) +
              (finish.tv_nsec - start.tv_nsec) / 1000000000.0;

    while (recv(fd, buf, sizeof(buf), MSG_DONTWAIT) > 0)
        count++;

    printf("Elapsed: %.3f seconds\n", elapsed);
    printf("Transmission attempts: %d\n", count);

    assert(reported_error == ETIMEDOUT);
    assert(count == 3);
    assert(elapsed >= 14.0 && elapsed < 20.0);

    puts("PASS: Bounded UDP transaction retries");

    close(fd);
    close(talkd[ntalk].fd);

    puts("=== All UDP transaction tests passed ===");

    return 0;
}
