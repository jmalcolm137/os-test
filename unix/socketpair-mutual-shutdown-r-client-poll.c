/* Test Unix socket client mutual shutdown for read, and poll the client. */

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
		err(1, "client shutdown");
	if ( shutdown(server, SHUT_RD) < 0 )
		err(1, "server shutdown");
	struct pollfd pfd;
	memset(&pfd, 0, sizeof(pfd));
	pfd.fd = client;
	pfd.events = POLLIN | POLLOUT;
	int num_events = poll(&pfd, 1, 0);
	if ( num_events < 0 )
		err(1, "poll");
	// read is supposed to return 0.
	// write is supposed to succeed.
	// POLLIN is expected because read would return 0.
	// POLLOUT is expected because write would succeed.
	// POLLERR is not expected because read and write will succeed.
	// POLLHUP is not expected it is mutually incompatible with POLLOUT.
	// POLLNVAL is unexpected because the file descriptor is valid.
	if ( num_events == 0 )
		errx(1, "poll returned 0");
	printf("0");
	if ( pfd.revents & POLLIN )
		printf(" | POLLIN");
	if ( pfd.revents & POLLPRI )
		printf(" | POLLPRI");
	if ( pfd.revents & POLLOUT )
		printf(" | POLLOUT");
#if defined(POLLRDHUP) && POLLRDHUP != POLLHUP
	if ( pfd.revents & POLLRDHUP )
		printf(" | POLLRDHUP");
#endif
	if ( pfd.revents & POLLERR )
		printf(" | POLLERR");
	if ( pfd.revents & POLLHUP )
		printf(" | POLLHUP");
#if POLLRDNORM != POLLIN
	if ( pfd.revents & POLLRDNORM )
		printf(" | POLLRDNORM");
#endif
#if POLLRDBAND != POLLPRI
	if ( pfd.revents & POLLRDBAND )
		printf(" | POLLRDBAND");
#endif
#if POLLWRNORM != POLLOUT
	if ( pfd.revents & POLLWRNORM )
		printf(" | POLLWRNORM");
#endif
#if POLLWRBAND != POLLOUT
	if ( pfd.revents & POLLWRBAND )
		printf(" | POLLWRBAND");
#endif
	putchar('\n');
	return 0;
}
