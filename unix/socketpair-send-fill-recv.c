/* Test Unix socket filling a buffer with send and emptying with recv. */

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
	// The test is supposed to exit 0.
	return 0;
}
