/* Test Unix socket filling a buffer with send, emptying with recv, and poll. */

#include "suite.h"

int main(void)
{
	int fds[2];
	if ( socketpair(AF_UNIX, SOCK_STREAM, 0, fds) < 0 )
		err(1, "socketpair");
	int client = fds[0];
	int server = fds[1];
	unsigned char buf[64];
	ssize_t sent = 0;
	ssize_t amount;
	while ( true )
	{
		for ( size_t i = 0; i < sizeof(buf); i++ )
			buf[i] = (sent + i) & 0xFF;
		amount = send(client, buf, sizeof(buf), 0);
		if ( amount < 0 )
		{
			if ( 0 < sent && (errno == EWOULDBLOCK || errno == EAGAIN) )
				break;
			err(1, "client send");
		}
		if ( amount == 0 )
			errx(1, "client send returned 0 unexpectedlty");
		if ( sent == 0 && fcntl(client, F_SETFL, O_NONBLOCK) < 0 )
			err(1, "fcntl F_SETFL O_NONBLOCK");
		sent += amount;
	}
	ssize_t received = 0;
	while ( received < sent )
	{
		amount = recv(server, buf, sizeof(buf), 0);
		if ( amount < 0 )
			err(1, "server recv");
		if ( amount == 0 )
			errx(1, "server recv returned 0 unexpectedlty");
		for ( ssize_t i = 0; i < amount; i++ )
			if ( buf[i] != ((received + i) & 0xFF) )
				errx(1, "server received wrong data");
		received += amount;
	}
	struct pollfd pfd;
	memset(&pfd, 0, sizeof(pfd));
	pfd.fd = client;
	pfd.events = POLLIN | POLLOUT;
	int num_events = poll(&pfd, 1, 0);
	if ( num_events < 0 )
		err(1, "poll");
	// read is supposed to block.
	// write is supposed to succeed.
	// POLLIN is not expected because read would block.
	// POLLOUT is expected because write would not block.
	// POLLERR is unexpected because there is no error.
	// POLLHUP is unexpected because the connection is established.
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
