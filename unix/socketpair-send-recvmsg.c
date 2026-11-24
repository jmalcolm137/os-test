/* Test Unix socket send and recvfrom. */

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
	struct msghdr hdr =
	{
		.msg_iov = &iov,
		.msg_iovlen = 1,
	};
	amount = recvmsg(server, &hdr, 0);
	if ( amount < 0 )
		err(1, "server recvmsg");
	if ( amount != 1 )
		errx(1, "server recvmsg did not return 1");
	if ( x != 'x' )
		errx(1, "server did not receive x");
	// The test is supposed to exit 0.
	return 0;
}
