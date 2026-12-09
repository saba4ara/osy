#pragma once

/*
 * System calls use the SYSCALL instruction: system call number is
 * passed in rax, arguments in rdi, rsi, rdx and the result is returned
 * in rax. SYSCALL itself clobbers rcx and r11.
 */
static inline unsigned long syscall3(unsigned long w0, unsigned long w1, unsigned long w2)
{
    asm volatile ("syscall"
                  : "+a" (w0) : "D" (w1), "S" (w2) : "rcx", "r11", "memory");
    return w0;
}

static inline unsigned long syscall2(unsigned long w0, unsigned long w1)
{
    asm volatile ("syscall"
                  : "+a" (w0) : "D" (w1) : "rcx", "r11", "memory");
    return w0;
}
