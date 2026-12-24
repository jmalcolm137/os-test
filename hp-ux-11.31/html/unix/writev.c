/*[XSI]*/
/* Test writev without a specified destination. */

#include <sys/uio.h>

#include "suite.h"

int main(void)
{
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( fd < 0 )
		err(1, "socket");
	char x = 'x';
	struct iovec iov = { .iov_base = &x, .iov_len = 1 };
	// writev is supposed to fail ENOTCONN because the socket is not connected.
	// Haiku will fail EDESTADDRREQ, but this error is wrong, because it is used
	// only for non-connection mode sockets and AF_UNIX SOCK_STREAM is
	// connection mode.
	if ( writev(fd, &iov, 1) < 0 )
		err(1, "writev");
	return 0;
}
