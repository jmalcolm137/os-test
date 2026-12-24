/* Test Unix socket sendto and recv. */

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
	amount = sendto(client, &c, sizeof(c), 0, NULL, 0);
	if ( amount < 0 )
		err(1, "client sendto");
	if ( amount != 1 )
		errx(1, "client sendto did not return 1");
	char x;
	amount = recv(server, &x, sizeof(x), 0);
	if ( amount < 0 )
		err(1, "server recv");
	if ( amount != 1 )
		errx(1, "server recv did not return 1");
	if ( x != 'x' )
		errx(1, "server did not receive x");
	// The test is supposed to exit 0.
	return 0;
}
