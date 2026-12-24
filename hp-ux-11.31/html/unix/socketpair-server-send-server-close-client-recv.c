/* Test Unix socket server send, closing the server, and client recv. */

#include "suite.h"

int main(void)
{
	signal(SIGPIPE, sigpipe);
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	ssize_t amount;	
	char c = 'x';
	amount = send(server, &c, sizeof(c), 0);
	if ( amount < 0 && errno == EPIPE )
		warn("server send");
	else if ( amount < 0 )
		err(1, "server send");
	else if ( amount != 1 )
		errx(1, "server send did not return 1");
	close(server);
	// recv will return 1 on the first call.
	char x;
	amount = recv(client, &x, sizeof(x), 0);
	if ( amount < 0 )
		err(1, "first client recv");
	if ( amount == 0 )
		errx(1, "first client recv == 0");
	if ( amount != 1 )
		errx(1, "first client recv did not return 1");
	if ( x != 'x' )
		errx(1, "client did not receive x");
	// recv will return 0 on the second call.
	amount = recv(client, &x, sizeof(x), 0);
	if ( amount < 0 )
		err(1, "second client recv");
	if ( amount != 0 )
		errx(1, "second client recv did not return 0");
	// The test is supposed to exit 0.
	return 0;
}
