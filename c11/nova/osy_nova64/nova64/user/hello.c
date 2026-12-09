#include "stdio.h"
#include "mem_alloc.h"
#include "string.h"
#include "syscall.h"

void *brk(void *address)
{
    return (void*)syscall2(3, (unsigned long)address);
}

int uninitialized_var;
int initialized_var = 42;

int main ()
{
    printf("Hello from NOVA userspace!\n");

    printf("Variables test: uninitialized_var=%d initialized_var=%d\n",
           uninitialized_var, initialized_var);

    void *b = brk(0);
    printf("current break: %p\n", b);
    brk((void*)0x40a000);
    b = brk(0);
    printf("new break: %p\n", b);

    while (1) ;
}
