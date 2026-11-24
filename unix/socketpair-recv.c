/* Test Unix socket recv (without data). */

#include "suite.h"

int main(void)
{
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	if ( fcntl(server, F_SETFL, O_NONBLOCK) < 0 )
		err(1, "fnctl F_SETFL O_NONBLOCK");
	ssize_t amount;
	char x;
	// The test is supposed to fail EAGAIN or EWOULDBLOCK.
	amount = recv(server, &x, sizeof(x), 0);
	if ( amount < 0 )
		err(1, "server recv");
	if ( amount != 0 )
		errx(1, "server recv = %zi", amount);
	return 0;
}
