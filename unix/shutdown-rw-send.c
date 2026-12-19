/* Test shutdown for read+write on a fresh socket, and try send. */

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
	// shutdown is supposed to fail ENOTCONN because the socket was not
	// connected. However, shutdown will somehow succeed on many systems
	// including Linux and the BSDs (except FreeBSD), but POSIX says the call
	// shall fail ENOTCONN in this case.
	if ( shutdown(listener, SHUT_RDWR) < 0 )
		err(1, "shutdown");
	char x = 'x';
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
