/* Test Unix socket server close and then client shutdown for read+write. */

#include "suite.h"

int main(void)
{
	signal(SIGPIPE, sigpipe);
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	close(server);
	// It is unclear how to handle this situation per POSIX, but ENOTCONN is
	// acceptable since the remote has fully closed the connection, and there
	// isn't any half open state. On the other hand, the connection was
	// gracefully closed by the other hand, and gracefully shutting down can
	// work perfectly too since there is no error condition, so returning 0 here
	// is probably the better outcome (and happens on most systems).
	if ( shutdown(client, SHUT_RDWR) < 0 )
		err(1, "shutdown");
	return 0;
}
