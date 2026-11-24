/* Test pread without a specified destination. */

#include "suite.h"

int main(void)
{
	int fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if ( fd < 0 )
		err(1, "socket");
	char x;
	// pread is supposed to fail ESPIPE.
	if ( pread(fd, &x, sizeof(x), 0) < 0 )
		err(1, "pread");
	return 0;
}
