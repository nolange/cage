/*
 * Copyright (C) 2022 Norbert Lange
 *
 * See the LICENSE file accompanying this file.
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include <unistd.h>

#include <sys/socket.h>
#include <sys/un.h>

static int
systemd_get_notifyaddress_int(struct sockaddr_un *pAddr, const char *path)
{
	/* this also ensures the remaining bytes are set to zero */
	int len = (int) (stpncpy(pAddr->sun_path, path, sizeof(pAddr->sun_path) - 1) - pAddr->sun_path);

	pAddr->sun_family = AF_UNIX;

	switch (path[0]) {
	case '@':
		pAddr->sun_path[0] = '\0';
		break;
	case '/':
		/* filesystempath includes NUL Byte */
		len += 1;
		break;
	default:
		len = 0;
	}

	return (len >= 2 && len <= (int) sizeof(pAddr->sun_path)) ? (int) offsetof(struct sockaddr_un, sun_path) + len
								  : -EINVAL;
}

int
systemd_get_notifyaddress(struct sockaddr_un *pAddr, int clearenv)
{
	const char *path = getenv("NOTIFY_SOCKET");
	int len = 0;
	if (path)
		len = systemd_get_notifyaddress_int(pAddr, path);
	if (clearenv)
		unsetenv("NOTIFY_SOCKET");
	return len;
}

int
systemd_send_ready_single()
{
	struct sockaddr_un sockun;
	int addlen = systemd_get_notifyaddress(&sockun, 1);

	if (addlen < 0)
		return addlen;

	int unixdgram = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	if (unixdgram >= 0) {
		ssize_t r = sendto(unixdgram, "READY=1", sizeof("READY=1") - 1, 0, &sockun, addlen);
		close(unixdgram);
		return r >= 0 ? (int) r : -errno;
	}
	return unixdgram;
}
