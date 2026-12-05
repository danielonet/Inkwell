/* Assembly, passed through the C preprocessor. */
#include <asm_defs.h>

	.text
	.globl add_two
add_two:
	pushq %rbp			// keep the frame
	movq %rsp, %rbp
	movl %edi, %eax
	addl $2, %eax
	popq %rbp
	ret
