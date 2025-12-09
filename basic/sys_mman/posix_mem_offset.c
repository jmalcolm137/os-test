/*[TYM]*/
/* Test whether a basic posix_mem_offset invocation works. */

#include <sys/mman.h>

#include "../basic.h"

int main(void)
{
	// If the memory object specified by fildes is not a typed memory object,
	// then the behavior of this function is implementation-defined.
	errx(1, "Unlike shared memory objects, there is no way within POSIX.1-2024 "
	        "for a program to create a typed memory object.");
	posix_mem_offset(NULL, 0, NULL, NULL, NULL);
	return 0;
}
