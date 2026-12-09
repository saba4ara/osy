/*
 * Startup Code
 *
 * Copyright (C) 2009-2011 Udo Steinberg <udo@hypervisor.org>
 * Economic rights: Technische Universitaet Dresden (Germany)
 *
 * Copyright (C) 2012-2013 Udo Steinberg, Intel Corporation.
 * Copyright (C) 2019-2026 Udo Steinberg, BlueRock Security, Inc.
 *
 * This file is part of the NOVA microhypervisor.
 *
 * NOVA is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * NOVA is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License version 2 for more details.
 */

#include "arch.hpp"
#include "memory.hpp"
#include "multiboot.hpp"
#include "selectors.hpp"

#define PTE_ATTR_P      BIT (0)     // Present
#define PTE_ATTR_W      BIT (1)     // Writable
#define PTE_ATTR_U      BIT (2)     // User
#define PTE_ATTR_A      BIT (5)     // Accessed
#define PTE_ATTR_D      BIT (6)     // Dirty
#define PTE_ATTR_S      BIT (7)     // Superpage
#define PTE_ATTR_G      BIT (8)     // Global

.global                 __init_bsp

/*
 * Store a page-table entry pointing to PHYS into the level-L table PTAB
 * at the index corresponding to the virtual address VIRT
 */
.macro                  PTE_FIX L, PTAB, VIRT, PHYS, ATTR
                        movl    $((\PHYS) + (\ATTR)), (\PTAB) + __SIZEOF_POINTER__ * ((\VIRT) >> LEVL_BITS (\L) & (BIT (PTE_BPL) - 1))
.endm

/*
 * Initialization Code
 *
 * The code in this section runs at its physical (load) address. Data in
 * other sections must be accessed via their physical address (SYMBOL - OFFSET).
 */
.section .init

/*
 * 32-bit Startup Code
 */
.code32

__init_bsp:             // Ensure flags are in a defined state
                        cld
                        cli

                        // Check if we launched via Multiboot v1
                        cmp     $MULTIBOOT_V1_LOADER, %eax
                        je      .Lmb_ok

.Lcrash:                // Crash and burn
                        ud2
                        jmp     .
.Lmb_ok:
                        // Store boot parameters
                        mov     %eax, multiboot_p0 - OFFSET
                        mov     %ebx, multiboot_p1 - OFFSET

                        // Get serial port base address from BIOS data area
                        movzwl  0x400, %eax
                        test    %eax, %eax
                        jz      1f
                        mov     %ax, __serial_base - OFFSET
1:
                        // Configure Page Tables: Identity mapping of the load section (2M page)
                        PTE_FIX 3, PT3S_HPAS, LOAD_ADDR, PT2L_HPAS, PTE_ATTR_A | PTE_ATTR_W | PTE_ATTR_P
                        PTE_FIX 2, PT2L_HPAS, LOAD_ADDR, PT1L_HPAS, PTE_ATTR_A | PTE_ATTR_W | PTE_ATTR_P
                        PTE_FIX 1, PT1L_HPAS, LOAD_ADDR, LOAD_ADDR, PTE_ATTR_S | PTE_ATTR_D | PTE_ATTR_A | PTE_ATTR_W | PTE_ATTR_P

                        // Configure Page Tables: Link section, i.e. the whole kernel image incl. memory pool (2M pages)
                        PTE_FIX 3, PT3S_HPAS, LINK_ADDR, PT2H_HPAS, PTE_ATTR_A | PTE_ATTR_W | PTE_ATTR_P
                        PTE_FIX 2, PT2H_HPAS, LINK_ADDR, PT1H_HPAS, PTE_ATTR_A | PTE_ATTR_W | PTE_ATTR_P

                        lea     PT1H_HPAS + __SIZEOF_POINTER__ * (LINK_ADDR >> LEVL_BITS (1) & (BIT (PTE_BPL) - 1)), %edx
                        lea     NOVA_HPAS + (PTE_ATTR_G | PTE_ATTR_S | PTE_ATTR_D | PTE_ATTR_A | PTE_ATTR_W | PTE_ATTR_P), %ecx
                        lea     NOVA_HPAE, %eax
.Lpte_loop:             mov     %ecx, (%edx)
                        add     $__SIZEOF_POINTER__, %edx
                        add     $PAGE_SIZE (1), %ecx
                        cmp     %eax, %ecx
                        jb      .Lpte_loop

                        // Enable long mode, NX and SYSCALL/SYSRET
                        mov     $0xc0000080, %ecx
                        rdmsr
                        or      $EFER_NXE | EFER_LME | EFER_SCE, %eax
                        wrmsr

                        // Enable paging (this activates long mode)
                        lea     STACK, %esp
                        lea     PT3S_HPAS, %ecx
                        mov     $CR4_OSXMMEXCPT | CR4_OSFXSR | CR4_PGE | CR4_PAE | CR4_DE, %edx
                        mov     $CR0_PG | CR0_WP | CR0_NE | CR0_MP | CR0_PE, %eax
                        mov     %edx, %cr4
                        mov     %ecx, %cr3
                        mov     %eax, %cr0

                        // Load boot GDT and jump to 64-bit code
                        lgdt    .Lboot_gdt_pd
                        ljmp    $SEL_KERN_CODE, $__init_all

/*
 * Global Descriptor Table (GDT) used during boot
 */
                        .balign 8
__boot_gdt:             .quad   0                               // SEL_NULL
                        .quad   0x00a09b0000000000              // SEL_KERN_CODE (64-bit)
                        .quad   0x00a0930000000000              // SEL_KERN_DATA (64-bit)
.Lboot_gdt:

.Lboot_gdt_pd:          .word   .Lboot_gdt - __boot_gdt - 1     // Pseudo Descriptor Limit
                        .long   __boot_gdt                      // Pseudo Descriptor Base

/*
 * 64-bit Startup Code
 */
.code64

__init_all:             mov     $.Lhigh, %rax                   // Continue at the link address
                        jmp     *%rax

.text

.Lhigh:                 mov     $SEL_KERN_DATA, %ecx
                        mov     %cx, %ss
                        xor     %ecx, %ecx
                        mov     %cx, %ds
                        mov     %cx, %es
                        mov     %cx, %fs
                        mov     %cx, %gs

                        // Initialize kmem offset (physical to virtual address of kernel memory)
                        lea     NOVA_HPAS, %rax
                        lea     LINK_ADDR, %rdi
                        sub     %rax, %rdi
                        mov     %rdi, __kmem_offset

                        lea     DSTK_TOP, %rsp
                        call    init

                        lea     DSTK_TOP, %rsp
                        jmp     bootstrap
