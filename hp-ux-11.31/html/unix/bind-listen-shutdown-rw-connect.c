/* Test shutdown for read+write on a listening socket, and try connecting to
    it. */

#include "suite.h"

static char* tmpdir;
static char* socket_path;
static char* other_path;

static void cleanup(void)
{
	if ( socket_path )
		unlink(socket_path);
	if ( other_path )
		unlink(other_path);
	if ( tmpdir )
		rmdir(tmpdir);
}

int main(void)
{
	if ( atexit(cleanup) )
		err(1, "atexit");
	tmpdir = create_tmpdir();
	if ( !(socket_path = join_paths(tmpdir, "socket")) ||
	     !(other_path = join_paths(tmpdir, "other")) )
		err(1, "malloc");
	int listener = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( listener < 0 )
		err(1, "first socket");
	struct sockaddr_un local = { .sun_family = AF_UNIX };
	if ( sizeof(local.sun_path) <= strlen(socket_path) )
		errx(1, "path is too long for a unix socket: %s", socket_path);
	strcpy(local.sun_path, socket_path);
	if ( bind(listener, (struct sockaddr*) &local, sizeof(local)) < 0 )
		err(1, "first bind");
	if ( listen(listener, 1) < 0 )
		err(1, "first listen");
	// shutdown is supposed to fail ENOTCONN but systems may implement a
	// nonstandard extension to shut down additional incoming connections.
	if ( shutdown(listener, SHUT_RDWR) < 0 )
		err(1, "shutdown");
	int other = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( other < 0 )
		err(1, "second socket");
	struct sockaddr_un other_local = { .sun_family = AF_UNIX };
	if ( sizeof(other_local.sun_path) <= strlen(other_path) )
		errx(1, "path is too long for a unix socket: %s", other_path);
	strcpy(other_local.sun_path, other_path);
	if ( bind(other, (struct sockaddr*) &other_local, sizeof(other_local)) < 0 )
		err(1, "second bind");
	if ( listen(other, 1) < 0 )
		err(1, "second listen");
#ifdef __sortix__
	alarm(1); // Catch systems that wrongly block until accept.
#endif
	// As a nonstandard extension, connect may fail EOPNOTSUPP because the
	// socket is still a listening socket (even if shut down) (which may be the
	// same value as the ENOTSUP error).
	if ( connect(listener, (struct sockaddr*) &other_local,
	             sizeof(other_local)) < 0 )
		err(1, "connect");
#ifdef __sortix__
	alarm(0);
#endif
	return 0;
}
