/*[XSI]*/
/* Test Unix socket send and readv. */

#include <sys/uio.h>

#include "suite.h"

int main(void)
{
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	ssize_t amount;
	char c = 'x';
	amount = send(client, &c, sizeof(c), 0);
	if ( amount < 0 )
		err(1, "client send");
	if ( amount != 1 )
		errx(1, "client send did not return 1");
	char x;
	struct iovec iov = { .iov_base = &x, .iov_len = 1 };
	amount = readv(server, &iov, 1);
	if ( amount < 0 )
		err(1, "server readv");
	if ( amount != 1 )
		errx(1, "server readv did not return 1");
	if ( x != 'x' )
		errx(1, "server did not receive x");
	// The test is supposed to exit 0.
	return 0;
}
