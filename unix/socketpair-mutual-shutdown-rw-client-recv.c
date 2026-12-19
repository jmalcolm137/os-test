/* Test Unix socket client mutual shutdown for read+write, and client recv. */

#include "suite.h"

int main(void)
{
	signal(SIGPIPE, sigpipe);
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	if ( shutdown(client, SHUT_RDWR) < 0 )
		err(1, "client shutdown");
	if ( shutdown(server, SHUT_RDWR) < 0 )
		err(1, "server shutdown");
	if ( fcntl(client, F_SETFL, O_NONBLOCK) < 0 )
		err(1, "fcntl F_SETFL O_NONBLOCK");
	ssize_t amount;
	char x;
	amount = recv(client, &x, sizeof(x), 0);
	if ( amount < 0 )
		err(1, "client recv");
	if ( amount != 0 )
		errx(1, "client recv = %zi", amount);
	// The test is supposed to exit 0.
	return 0;
}
