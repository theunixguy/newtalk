/*
 * NewTalk modifications: 2026-12-17
 * Harden terminal selection and limit announcement rates.
 * Original copyright and license terms remain unchanged.
 */

/*
 * Copyright (c) 1983 Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

/*
 * From: @(#)process.c	5.10 (Berkeley) 2/26/91
 */
char rcsid[] = 
"$Id: process.c,v 1.14 1999/09/28 22:04:15 netbug Exp $";

/*
 * process.c handles the requests, which can be of three types:
 *	ANNOUNCE - announce to a user that a talk is wanted
 *	LEAVE_INVITE - insert the request into the table
 *	LOOK_UP - look up to see if a request is waiting in
 *		  in the table for the local user
 *	DELETE - delete invitation
 */

#include <sys/param.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
/* #include <netinet/ip.h> <--- unused? */
#include <netdb.h>
#include <syslog.h>
#include <stdio.h>
#include <string.h>
/* #include <paths.h> <---- unused? */
#include <utmp.h>
#include <time.h>
#include "prot_talkd.h"
#include "proto.h"

static int
check_one_utmp(const struct utmp *ut, const char *name)
{
	/* 
	 * We've got uptr->ut_name, and name, neither of which is
	 * necessarily null-terminated. Worse, either might be larger,
	 * depending on libc version. name came from a talkd
	 * structure, so it's at most NAME_SIZE.  ut->ut_name is at
	 * most UT_NAMESIZE. So the sum is guaranteed to hold
	 * either...
	 * Worse, strncmp isn't good enough. Suppose UT_NAMESIZE is 6 and 
	 * NAME_SIZE is 4, and ut_name is "abcdef" and name is "abcd".
	 * We don't really want those to match. Now, NAME_SIZE is 12, but
	 * UT_NAMESIZE is 256 on some platforms. I suppose maybe you *want*
	 * to be able to have name be a prefix of ut_name in this case, or
	 * you can't talk request people with huge names at all, but suppose
	 * there are several such people? Argh. *punt*
	 */
	char nametmp1[UT_NAMESIZE+NAME_SIZE+1];
	char nametmp2[UT_NAMESIZE+NAME_SIZE+1];

	strncpy(nametmp1, name, NAME_SIZE);
	strncpy(nametmp2, ut->ut_name, UT_NAMESIZE);
	nametmp1[NAME_SIZE] = 0;
	nametmp2[UT_NAMESIZE] = 0;

	if (strcmp(nametmp1, nametmp2)!=0) {
		debug("utmp: %s!=%s\n", nametmp1, nametmp2);
		return NOT_HERE;
	}
	debug("utmp: %s==%s\n", nametmp1, nametmp2);
	return SUCCESS;
}

static int
check_tty_perms(const char *tty, time_t *atime)
{
	struct stat statb;

	/* our current dir is /dev, no need to prepend it */
	if (stat(tty, &statb) != 0) {
		return FAILED;
	}
	if (!S_ISCHR(statb.st_mode)) {
		return FAILED;
	}
	if (!(statb.st_mode & 020)) {
		return PERMISSION_DENIED;
	}
	*atime = statb.st_atime;
	return SUCCESS;
}

/*
 * Search utmp for the local user
 */
static int
find_user(const char *name, char *tty)
{
	struct utmp *uptr;
	int found = 0, ok = 0, ret;
	time_t best_time = 0, this_time;
	char besttty[TTY_SIZE] = "";
	char ut_tty[sizeof(uptr->ut_line) + 1];

	setutent();
	while ((uptr = getutent()) != NULL) {
#ifdef USER_PROCESS
		if (uptr->ut_type != USER_PROCESS)
			continue;
#endif
		if (check_one_utmp(uptr, name) != SUCCESS)
			continue;

		/* ut_line is a fixed-width field, not necessarily a string. */
		memcpy(ut_tty, uptr->ut_line, sizeof(uptr->ut_line));
		ut_tty[sizeof(uptr->ut_line)] = '\0';

		if (!*ut_tty || strlen(ut_tty) >= TTY_SIZE)
			continue;

		/* An explicitly requested terminal must match exactly. */
		if (*tty && strcmp(tty, ut_tty) != 0)
			continue;

		ret = check_tty_perms(ut_tty, &this_time);

		if (*tty) {
			endutent();
			return ret;
		}

		found = 1;
		if (ret != SUCCESS)
			continue;

		ok = 1;
		if (!*besttty || this_time > best_time) {
			best_time = this_time;
			strcpy(besttty, ut_tty);
		}
	}
	endutent();

	strcpy(tty, besttty);
	return !found ? NOT_HERE : (!ok ? PERMISSION_DENIED : SUCCESS);
}

/*
 * Bound terminal notifications without changing the wire protocol.
 * Fixed-size tables bound memory usage.
 */
#define ANNOUNCE_WINDOW          60
#define ANNOUNCE_SOURCE_LIMIT     6
#define ANNOUNCE_RECIPIENT_LIMIT 12
#define ANNOUNCE_GLOBAL_LIMIT    60

static struct {
	u_int32_t address;
	unsigned int count;
} announce_sources[ANNOUNCE_GLOBAL_LIMIT];

static struct {
	char name[NAME_SIZE];
	unsigned int count;
} announce_recipients[ANNOUNCE_GLOBAL_LIMIT];

static unsigned int source_used;
static unsigned int recipient_used;
static unsigned int announce_count;
static time_t announce_window_start;
static int announce_window_started;

static int
allow_announce(const CTL_MSG *mp)
{
	struct timespec now;
	unsigned int i, j;

	if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
		return 0;

	if (!announce_window_started ||
	    now.tv_sec - announce_window_start >= ANNOUNCE_WINDOW) {
		announce_window_start = now.tv_sec;
		announce_window_started = 1;
		source_used = 0;
		recipient_used = 0;
		announce_count = 0;
	}

	if (announce_count >= ANNOUNCE_GLOBAL_LIMIT)
		return 0;

	for (i = 0; i < source_used; i++)
		if (announce_sources[i].address == mp->ctl_addr.ta_addr)
			break;

	if (i < source_used &&
	    announce_sources[i].count >= ANNOUNCE_SOURCE_LIMIT)
		return 0;

	for (j = 0; j < recipient_used; j++)
		if (strcmp(announce_recipients[j].name, mp->r_name) == 0)
			break;

	if (j < recipient_used &&
	    announce_recipients[j].count >= ANNOUNCE_RECIPIENT_LIMIT)
		return 0;

	if (i == source_used) {
		if (source_used >= ANNOUNCE_GLOBAL_LIMIT)
			return 0;
		announce_sources[i].address = mp->ctl_addr.ta_addr;
		announce_sources[i].count = 0;
		source_used++;
	}

	if (j == recipient_used) {
		if (recipient_used >= ANNOUNCE_GLOBAL_LIMIT)
			return 0;
		memcpy(announce_recipients[j].name, mp->r_name,
		       NAME_SIZE);
		announce_recipients[j].name[NAME_SIZE - 1] = 0;
		announce_recipients[j].count = 0;
		recipient_used++;
	}

	announce_sources[i].count++;
	announce_recipients[j].count++;
	announce_count++;

	return 1;
}

static void
do_announce(CTL_MSG *mp, CTL_RESPONSE *rp, const char *fromhost)
{
	CTL_MSG *ptr;
	int result;
	u_int32_t temp;

	/* 
	 * See if the user is logged in.
	 * Clobbers mp->r_tty, replacing it with the tty to page them on.
	 * (If mp->r_tty is not empty, should only return that tty, or fail.)
	 */
	result = find_user(mp->r_name, mp->r_tty);
	if (result != SUCCESS) {
		rp->answer = result;
		return;
	}
	ptr = find_request(mp);
	if (ptr == NULL) {
		if (!allow_announce(mp)) {
			rp->answer = FAILED;
			return;
		}
		insert_table(mp, rp);
		if (rp->answer != SUCCESS)
			return;
		rp->answer = announce(mp, fromhost);
		return;
	}

	/*
	 * Voodoo #1: if the client is opposite-endian and old/broken,
	 * it will have added one to the id while it was byte-swapped.
	 * Try undoing this. If it matches the id we have on file, it
	 * was a broken attempt to re-announce.
	 * We don't use ntohl because if we're big-endian ntohl is a nop.
	 */
	temp = byte_swap32(byte_swap32(mp->id_num)-1);

	if (mp->id_num > ptr->id_num || temp==ptr->id_num) {
		/*
		 * This is an explicit re-announce, so update the id_num
		 * field to avoid duplicates and re-announce the talk.
		 */
		if (!allow_announce(mp)) {
			rp->answer = FAILED;
			return;
		}
		ptr->id_num = new_id();
		rp->id_num = htonl(ptr->id_num);
		rp->answer = announce(mp, fromhost);
	} 
	else {
		/* duplicated or garbage request, so ignore it */
		rp->id_num = htonl(ptr->id_num);
		rp->answer = SUCCESS;
	}
}

void
process_request(CTL_MSG *mp, CTL_RESPONSE *rp, const char *fromhost)
{
	CTL_MSG *ptr;

	/* Ensure null-termination */
	mp->l_name[sizeof(mp->l_name)-1] = 0;
	mp->r_name[sizeof(mp->r_name)-1] = 0;
	mp->r_tty[sizeof(mp->r_tty)-1] = 0;
  
	rp->vers = TALK_VERSION;
	rp->type = mp->type;
	rp->id_num = htonl(0);
	if (mp->vers != TALK_VERSION) {
		syslog(LOG_WARNING, "Bad protocol version %d", mp->vers);
		rp->answer = BADVERSION;
		return;
	}
	mp->id_num = ntohl(mp->id_num);
	mp->pid = ntohl(mp->pid);
	print_request("process_request", mp);
  
	switch (mp->type) {
	  case ANNOUNCE:
		do_announce(mp, rp, fromhost);
		break;
	  case LEAVE_INVITE:
		ptr = find_request(mp);
		if (ptr != NULL) {
			rp->id_num = htonl(ptr->id_num);
			rp->answer = SUCCESS;
		} 
		else insert_table(mp, rp);
		break;
	  case LOOK_UP:
		ptr = find_match(mp);
		if (ptr != NULL) {
			rp->id_num = htonl(ptr->id_num);
			rp->addr = ptr->addr;
			rp->addr.ta_family = htons(ptr->addr.ta_family);
			rp->answer = SUCCESS;
		} 
		else rp->answer = NOT_HERE;
		break;
	  case DELETE:
		rp->answer = delete_invite(mp->id_num);
		break;
	  default:
		rp->answer = UNKNOWN_REQUEST;
		break;
	}
	print_response("process_request", rp);
}

