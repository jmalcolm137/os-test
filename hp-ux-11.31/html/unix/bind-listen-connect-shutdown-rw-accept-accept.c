/* Test listening on a socket, then connecting to it, shutting down the
   listening socket for read+write, and accepting the incoming connection,
   and then accepting another connection. */
   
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
	int client = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( client < 0 )
		err(1, "client socket");
#ifdef __sortix__
	alarm(1); // Catch systems that wrongly block until accept.
#endif
	if ( connect(client, (struct sockaddr*) &local, sizeof(local)) < 0 )
		err(1, "client connect");
#ifdef __sortix__
	alarm(0);
#endif
	// shutdown is supposed to fail ENOTCONN but systems may implement a
	// nonstandard extension to shut down additional incoming connections.
	if ( shutdown(listener, SHUT_RDWR) < 0 )
		err(1, "shutdown");
#ifdef __GNU__
	alarm(1); // Hurd may block indefinitely instead of failing.
#endif
	int server = accept(listener, NULL, NULL);
	if ( server < 0 )
		err(1, "first accept");
	// As a nonstandard extension, the test may fail ECONNABORTED or EINVAL
	// when there are no further incoming connections.
	int other_server = accept(listener, NULL, NULL);
	if ( other_server < 0 )
		err(1, "second accept");
	return 0;
}
