/* Test shutting down the client for write and client getpeername. */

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
	if ( shutdown(client, SHUT_WR) < 0 )
		err(1, "shutdown");
	struct sockaddr_un name = { .sun_path = "(uninitialized)" };
	socklen_t namelen = sizeof(name);
	// Solaris will EINVAL here, but the socket is only half closed and the
	// client can still receive data from the server, so connection isn't
	// fully shut down and I don't believe the POSIX "[EINVAL] The socket has
	// been shut down." case is true (and is not desirable).
	if ( getpeername(client, (struct sockaddr*) &name, &namelen) < 0 )
		err(1, "getpeername");
	if ( namelen <= offsetof(struct sockaddr_un, sun_path) )
		printf("(pathless)\n");
	// getpeername is supposed to return the socket's name.
	else if ( !strcmp(name.sun_path, socket_path) )
		printf("socket\n");
	else if ( name.sun_path[0] )
		printf("%s\n", name.sun_path);
	else
		printf("(empty)\n");
	return 0;
}
