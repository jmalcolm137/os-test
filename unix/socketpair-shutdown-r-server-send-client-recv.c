/* Test Unix socket shutdown for read, server send, and client recv. */

#include "suite.h"

int main(void)
{
	signal(SIGPIPE, sigpipe);
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	if ( shutdown(client, SHUT_RD) < 0 )
		err(1, "shutdown");
	ssize_t amount;
	char c = 'x';
	// SIGPIPE+EPIPE is supposed to happen here after client read shutdown.
	// UNKNOWN: Is it allowed to not tell the other end about the read shutdown,
	//          since TCP doesn't have that feature, and this area is
	//          underspecified for Unix sockets?
	amount = send(server, &c, sizeof(c), 0);
	if ( amount < 0 && errno == EPIPE )
		warn("server send");
	else if ( amount < 0 )
		err(1, "server send");
	else if ( amount != 1 )
		errx(1, "server send did not return 1");
	// recv is supposed to receive 0 bytes.
	// UNKNOWN: Is it allowed to deliver sent bytes anyway?
	char x;
	amount = recv(client, &x, sizeof(x), 0);
	if ( amount < 0 )
		err(1, "client recv");
	if ( amount == 0 )
		errx(1, "client recv == 0");
	if ( amount != 1 )
		errx(1, "client recv did not return 1");
	if ( x != 'x' )
		errx(1, "client did not receive x");
	return 0;
}
