/* Test Unix socket shutdown for read+write, and shutdown for read+write. */

#include "suite.h"

int main(void)
{
	signal(SIGPIPE, sigpipe);
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	if ( shutdown(client, SHUT_RDWR) < 0 )
		err(1, "first shutdown");
	if ( shutdown(client, SHUT_RDWR) < 0 )
		err(1, "second shutdown");
	// The test is supposed to exit 0.
	return 0;
}
