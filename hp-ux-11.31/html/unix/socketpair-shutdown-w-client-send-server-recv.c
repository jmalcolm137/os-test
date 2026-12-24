/* Test Unix socket shutdown for write, client send, and server recv. */

#include "suite.h"

int main(void)
{
	signal(SIGPIPE, sigpipe);
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	if ( shutdown(client, SHUT_WR) < 0 )
		err(1, "shutdown");
	ssize_t amount;
	char c = 'x';
	// send is supposed to SIGPIPE+EPIPE.
	amount = send(client, &c, sizeof(c), 0);
	if ( amount < 0 && errno == EPIPE )
		warn("client send");
	else if ( amount < 0 )
		err(1, "client send");
	else if ( amount != 1 )
		errx(1, "client send did not return 1");
	char x;
	amount = recv(server, &x, sizeof(x), 0);
	if ( amount < 0 )
		err(1, "server recv");
	if ( amount == 0 )
		errx(1, "server recv == 0");
	if ( amount != 1 )
		errx(1, "server recv did not return 1");
	if ( x != 'x' )
		errx(1, "server did not receive x");
	// The test is supposed to exit 0.
	return 0;
}
