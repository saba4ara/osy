# NOVA Microhypervisor (minimal x86_64 version for teaching)

This is a heavily stripped-down version of the
[NOVA microhypervisor](https://github.com/udosteinberg/NOVA) used for
teaching operating systems. It contains only what is needed to boot and
run a single user-space program:

- Multiboot v1 boot (e.g. QEMU `-kernel` or GRUB), switch to 64-bit long mode
- serial console with `printf()` and `panic()`
- GDT, TSS, IDT; exceptions dump registers and stop the system
- legacy PIC initialized and masked (no interrupts are used)
- buddy allocator for physical memory (`Buddy::alloc()`, `Buddy::free()`)
- simple 4-level page-table manipulation (`Ptab::insert_mapping()` etc.)
- one execution context (`Ec`) that loads an ELF binary passed as the
  first Multiboot module and runs it in user mode
- system calls via the `SYSCALL` instruction (`kern/src/ec_syscall.cpp`)

Everything else (ACPI, SMP, IOMMU, virtualization, capabilities, IPC,
scheduling, other architectures, ...) was removed.

## Building and running

Required tools: gcc/g++ (>= 14), binutils, make and qemu-system-x86_64.

The kernel is in `kern/`, user-space programs in `user/`.

    make              # build the kernel (kern/build-x86_64/x86_64-nova{,.elf}) and user programs
    make run          # ... and run user/hello in QEMU
    make run ROOT=user/pagefault
    make -C kern DEBUG=   # optimized kernel without debug info and assertions
    make brute        # create nova-brute.tgz with your solution for upload to BRUTE

Debugging with gdb:

    make run-debug    # in one terminal
    make debug-kernel # in another terminal (or debug-user)

## System-call ABI

| Register | Meaning                                 |
| :------- | :-------------------------------------- |
| `rax`    | system call number / return value       |
| `rdi`    | 1st argument                            |
| `rsi`    | 2nd argument                            |
| `rdx`    | 3rd argument                            |
| `rcx`, `r11` | clobbered by `SYSCALL`/`SYSRET`     |

## Memory layout

| Virtual address                         | Content                        |
| :-------------------------------------- | :----------------------------- |
| `0x0` ... `0x7fffffffffff`              | user space                     |
| `0x400000`                              | user program (code and data)   |
| `0x7fffffffe000`                        | user stack (one page)          |
| `0xffffffff80000000` (`LINK_ADDR`)      | kernel image and memory pool   |
| `0xffffffffbe000000` (`REMAP_ADDR`)     | temporary mapping (`Ptab::remap()`) |

## License

The source code is licensed under the GPL version 2.
