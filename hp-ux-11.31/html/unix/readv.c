/*[XSI]*/
/* Test readv without a specified destination. */

#include <sys/uio.h>

#include "suite.h"

int main(void)
{
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( fd < 0 )
		err(1, "socket");
	char x;
	struct iovec iov = { .iov_base = &x, .iov_len = 1 };
	// readv is supposed to fail ENOTCONN because the socket is not connected.
	// Linux will fail EINVAL in this case for some reason, but POSIX specifies
	// ENOTCONN and all other systems do ENOTCONN.
	if ( readv(fd, &iov, 1) < 0 )
		err(1, "readv");
	return 0;
}
