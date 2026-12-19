/* Test shutdown for read+write on a listening socket, and try send. */

#include "suite.h"

static char* tmpdir;
static char* socket_path;

static void cleanup(void)
{
	if ( socket_path )
		unlink(socket_path);
	if ( tmpdir )
		rmdir(tmpdir);
}

int main(void)
{
	signal(SIGPIPE, sigpipe);
	if ( atexit(cleanup) )
		err(1, "atexit");
	tmpdir = create_tmpdir();
	if ( !(socket_path = join_paths(tmpdir, "socket")) )
		err(1, "malloc");
	int listener = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( listener < 0 )
		err(1, "socket");
	struct sockaddr_un local = { .sun_family = AF_UNIX };
	if ( sizeof(local.sun_path) <= strlen(socket_path) )
		errx(1, "path is too long for a unix socket: %s", socket_path);
	strcpy(local.sun_path, socket_path);
	if ( bind(listener, (struct sockaddr*) &local, sizeof(local)) < 0 )
		err(1, "bind");
	if ( listen(listener, 1) < 0 )
		err(1, "listen");
	// shutdown is supposed to fail ENOTCONN but systems may implement a
	// nonstandard extension to shut down additional incoming connections.
	if ( shutdown(listener, SHUT_RDWR) < 0 )
		err(1, "shutdown");
	char x = 'x';
	// As a nonstandard extension, send may fail ENOTCONN because the socket is
	// not connected. BSD systems generally SIGPIPE+EPIPE in this case, which
	// is wrong because the socket is not connected.
	if ( send(listener, &x, sizeof(x), 0) < 0 )
		err(1, "send");
	int errnum;
	socklen_t errnumlen = sizeof(errnum);
	if ( getsockopt(listener, SOL_SOCKET, SO_ERROR, &errnum, &errnumlen) < 0 )
		err(1, "getsockopt: SO_ERROR");
	if ( errnum )
	{
		errno = errnum;
		err(1, "SO_ERROR");
	}
	return 0;
}
