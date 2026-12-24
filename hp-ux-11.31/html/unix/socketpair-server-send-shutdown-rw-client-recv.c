/* Test Unix socket server send, shutdown for read+write, and client recv. */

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
	if ( shutdown(client, SHUT_RDWR) < 0 )
		err(1, "shutdown");
	// It is unspecified whether "Disables further receive operations" means
	// that the receive queue is dropped, or just any additional data can't be
	// added unto it afterwards. Allow recv returning 0 or 1 here.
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
