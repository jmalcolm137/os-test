/* Test bind on a freshly made socket. */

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
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( fd < 0 )
		err(1, "socket");
	struct sockaddr_un local = { .sun_family = AF_UNIX };
	if ( sizeof(local.sun_path) <= strlen(socket_path) )
		errx(1, "path is too long for a unix socket: %s", socket_path);
	strcpy(local.sun_path, socket_path);
	if ( bind(fd, (struct sockaddr*) &local, sizeof(local)) < 0 )
		err(1, "bind");
	struct stat st;
	if ( stat(socket_path, &st) < 0 )
		err(1, "%s", "socket");
	bool good = true;
	if ( !S_ISSOCK(st.st_mode) )
	{
		warnx("socket is not a socket");
		good = false;
	}
	uid_t uid = getuid();
	if ( st.st_uid != uid )
	{
		warnx("socket has wrong owner (%ju instead of %ju)",
		      (uintmax_t) st.st_uid, (uintmax_t) uid);
		good = false;
	}
	// st_gid may vary depending on the parent directory on some systems.
	mode_t mask = umask(0);
	mode_t got_mode = st.st_mode & 07777;
	mode_t one_mode = 0666 & ~mask;
	mode_t two_mode = 0777 & ~mask;
	umask(mask);
	// POSIX does not even specify that the socket has a socket file in the
	// filesystem, let alone what its mode is, and whether umask applies.
	// However, the Unix spirit is that such a file does exist, and that the
	// mode is either 666 or 777 subject to the umask. However, AIX fails to
	// remove the umask bits, which creates an unexpected security concern and
	// it is punished here because it is a surprising problem in violation of
	// the so-called spirit of Unix (file creation is subject to umask).
	// 777 is the traditional mode, but 666 happens on Haiku and Hurd, and I see
	// no problem with either choice.
	if ( got_mode == one_mode )
		printf("0666 & ~umask\n");
	else if ( got_mode == two_mode )
		printf("0777 & ~umask\n");
	else
	{
		warnx("socket has wrong mode (%jo instead of %jo or %jo, umask %jo)",
		      (uintmax_t) got_mode, (uintmax_t) one_mode, (uintmax_t) two_mode,
		      (uintmax_t) mask);
		good = false;
	}
	return good ? 0 : 1;
}
