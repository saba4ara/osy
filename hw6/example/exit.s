	.text
	.global _start
_start:
	subq	$8, %rsp
	movl	$0x656e7770, (%rsp)	
	movw	$0x2164, 4(%rsp)	
	movb	$9, 6(%rsp)		
	incb	6(%rsp)			
	movl	$1, %eax		
	movl	$1, %edi
	movq	%rsp, %rsi
	movl	$7, %edx
	syscall
	movl	$60, %eax		
	movl	$0, %edi
	syscall
