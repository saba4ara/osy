	.text
	.global _start
_start:
	xor	%eax,%eax
	mov	$60,%al		// RAX = 60 (__NR_exit); "mov $60,%al" (b0 3c) nemá nulové bajty
	xor	%edi,%edi	// RDI = 0 (status)
	syscall			// exit(0)
