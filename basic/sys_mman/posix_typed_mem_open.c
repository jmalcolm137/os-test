/*[TYM]*/
/* Test whether a basic posix_typed_mem_open invocation works. */

#include <sys/mman.h>

#include "../basic.h"

int main(void)
{
	errx(1, "Unlike shared memory objects, there is no way within POSIX.1-2024 "
	        "for a program to create a typed memory object.");
	posix_typed_mem_open("", 0, 0);
}
