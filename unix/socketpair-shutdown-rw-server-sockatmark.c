/* Test Unix socket shutdown for read+write and then server sockatmark. */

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
		err(1, "shutdown");
	int ret;
	if ( (ret = sockatmark(server)) < 0 )
		err(1, "sockatmark");
	// sockatmark is supposed to return 0 because the socket is not at an
	// out-of-band mark.
	printf("%d\n", ret);
	return 0;
}
