/* Test getsockname on the server after the client has closed. */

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
		errx(1, "path is too long for an unix socket: %s", socket_path);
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
	int server = accept(listener, NULL, NULL);
	if ( server < 0 )
		err(1, "accept");
	close(client);
	struct sockaddr_un name = { .sun_path = "(uninitialized)" };
	socklen_t namelen = sizeof(name);
	// getpeername is supposed to provide the name of the client, which has
	// disconnected. The possible mandatory errors here are:
	// [EINVAL] The socket has been shut down.
	// [ENOTCONN] The socket is not connected or otherwise has not had the peer
	//            pre-specified.
	// Of these, EINVAL feels the most right because it corresponds to the
	// act of closing the connection, but one could argue for ENOTCONN instead.
	// ENOTCONN would certainly be a more readable error for users. We may want
	// a POSIX interpretation here to know if ENOTCONN is wrong.
	// The Linux behavior of providing the peer name anyway (possibly useful
	// for logging) is not permitted by POSIX, which does mandate the above
	// errors as 'shall fail' conditions.
	if ( getsockname(server, (struct sockaddr*) &name, &namelen) < 0 )
		err(1, "getsockname");
	if ( namelen <= offsetof(struct sockaddr_un, sun_path) )
		printf("(pathless)\n");
	// getsockname is supposed to return the name of the socket.
	else if ( !strcmp(name.sun_path, socket_path) )
		printf("socket\n");
	else if ( name.sun_path[0] )
		printf("%s\n", name.sun_path);
	else
		printf("(empty)\n");
	return 0;
}
