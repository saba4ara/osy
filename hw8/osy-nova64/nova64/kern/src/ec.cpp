/*
 * Execution Context
 *
 * Copyright (C) 2009-2011 Udo Steinberg <udo@hypervisor.org>
 * Economic rights: Technische Universitaet Dresden (Germany)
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

#include "bits.hpp"
#include "cr.hpp"
#include "ec.hpp"
#include "elf.hpp"
#include "entry.hpp"
#include "kmem.hpp"
#include "multiboot.hpp"
#include "ptab.hpp"
#include "stdio.hpp"
#include "string.hpp"

Ec * Ec::current;

uintptr_t Ec::break_min;
uintptr_t Ec::break_current;

Ec::Ec (void (*f)(), uintptr_t mbi) : cont (f)
{
    regs.sys.rdi = mbi;     // Store Multiboot info to user-space rdi register (1st argument)
}

void Ec::ret_user_sysret()
{
    // SYSRET loads RIP from RCX and RFLAGS from R11. Intel requires a
    // canonical RIP in RCX to avoid #GP in kernel mode (CVE-2012-0217).
    asm volatile ("lea %0, %%rsp;"     // Load address of current->regs
                  EXPAND (LOAD_GPR)     // Restore all registers from there
                  "mov %%r11, %%rsp;"   // User RSP (see entry_sys)
                  "mov %1, %%r11;"
                  "and %%r11, %%rcx;"   // Canonical user RIP
                  "mov %2, %%r11;"      // User RFLAGS
                  "sysretq"
                  : : "m" (current->regs), "i" (USER_ADDR - 1), "i" (RFL_IF | RFL_1) : "memory");

    UNREACHED;
}

void Ec::ret_user_iret()
{
    asm volatile ("lea %0, %%rsp;"
                  EXPAND (LOAD_GPR IRET)
                  : : "m" (current->regs) : "memory");

    UNREACHED;
}

void Ec::root_invoke()
{
    // Bootloader passed us the "Multiboot information" data
    // structure. Among other things, it contains the physical address
    // of the user space application we want to execute.

    // To access the data at physical address, we have to "map" them
    // to virtual memory. Ptab::remap() creates a temporary mapping of
    // (at least) 2 MB.
    auto const mbi { static_cast<Multiboot *>(Ptab::remap (current->regs.sys.rdi)) };

    if (!(mbi->flags & Multiboot::MODULES) || (mbi->mods_count < 1))
        panic ("No multiboot modules");

    // Copy module descriptor to local variable
    Multiboot_module const mod { *static_cast<Multiboot_module *>(Ptab::remap (mbi->mods_addr)) };

    if (mod.mod_start % PAGE_SIZE (0))
        panic ("Module not page-aligned");

    // Get ELF header from the binary
    auto const eh { static_cast<Eh *>(Ptab::remap (mod.mod_start)) };
    if (!eh->valid (ELF_MACHINE))
        panic ("No ELF");

    current->regs.ip() = eh->entry; // Initial rip (why rcx? see sysret instruction)

    unsigned const count { eh->ph_count };

    auto ph { reinterpret_cast<Ph *>(reinterpret_cast<uintptr_t>(eh) + eh->ph_offset) };

    for (unsigned i = 0; i < count; i++, ph++) {

        if (ph->type == Ph::Type::PT_LOAD) {

            if (ph->f_size > ph->m_size || ph->v_addr % PAGE_SIZE (0) != ph->f_offs % PAGE_SIZE (0) || ph->v_addr + ph->m_size >= USER_ADDR)
                panic ("Bad ELF");

            uintptr_t attr { Ptab::PRESENT | Ptab::USER };
            if (ph->flags & Ph::Perm::W)
                attr |= Ptab::RW;
            if (!(ph->flags & Ph::Perm::X))
                attr |= Ptab::NX;

            uintptr_t virt  { aligned_dn (PAGE_SIZE (0), ph->v_addr) };
            uintptr_t phys  { aligned_dn (PAGE_SIZE (0), ph->f_offs + mod.mod_start) };
            uintptr_t fsize { aligned_up (PAGE_SIZE (0), ph->v_addr % PAGE_SIZE (0) + ph->f_size) };
            uintptr_t msize { aligned_up (PAGE_SIZE (0), ph->v_addr % PAGE_SIZE (0) + ph->m_size) };

            while (msize > 0) {
                if (fsize == 0) {
                    void *page = Buddy::alloc (0, Buddy::Fill::BITS0);
                    if (!page)
                        panic ("Not enough memory");
                    phys = Kmem::ptr_to_phys (page);
                }
                if (!Ptab::insert_mapping (virt, phys, attr))
                    panic ("Not enough memory");
                phys += PAGE_SIZE (0);
                virt += PAGE_SIZE (0);
                msize -= PAGE_SIZE (0);
                fsize -= fsize ? PAGE_SIZE (0) : 0;
            }

            // Zero .bss
            if (ph->m_size > ph->f_size)
                memset (reinterpret_cast<void *>(ph->v_addr + ph->f_size), 0, ph->m_size - ph->f_size);

            Ec::break_min = Ec::break_current = virt;
        }
    }

    // Allocate one page of memory for user space stack
    void *stack = Buddy::alloc (0, Buddy::Fill::BITS0);
    if (!stack)
        panic ("Not enough memory");

    // Map the stack page just below USER_STACK_TOP (0x7fffffffe000 ... 0x7ffffffff000)
    if (!Ptab::insert_mapping (USER_STACK_TOP - PAGE_SIZE (0), Kmem::ptr_to_phys (stack), Ptab::PRESENT | Ptab::RW | Ptab::USER | Ptab::NX))
        panic ("Not enough memory");

    current->regs.sp() = USER_STACK_TOP;  // Initial rsp (why r11? see entry_sys and ret_user_sysret)

    ret_user_sysret();
}

static char const *const vec_desc[] {
    "Divide Error",
    "Debug Exception",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Undefined Opcode",
    "No Math Coprocessor",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack-Segment Fault",
    "General Protection",
    "Page Fault",
    "Reserved",
    "Math Fault",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
};

void Ec::handle_exc (Exc_regs *r)
{
    auto const cr2 { Cr::get_cr2() };

    printf ("\nEc::handle_exc %s in %s mode (rip=%#lx cr2=%#lx err=%#lx)\n",
            r->vec < array_size (vec_desc) ? vec_desc[r->vec] : "Unknown",
            r->user() ? "user" : "kernel", r->rip, cr2, r->err);
    printf ("rax=%#018lx rbx=%#018lx rcx=%#018lx rdx=%#018lx\n", r->sys.rax, r->sys.rbx, r->sys.rcx, r->sys.rdx);
    printf ("rsi=%#018lx rdi=%#018lx rbp=%#018lx rsp=%#018lx\n", r->sys.rsi, r->sys.rdi, r->sys.rbp, r->rsp);
    printf (" r8=%#018lx  r9=%#018lx r10=%#018lx r11=%#018lx\n", r->sys.r8, r->sys.r9, r->sys.r10, r->sys.r11);
    printf ("r12=%#018lx r13=%#018lx r14=%#018lx r15=%#018lx\n", r->sys.r12, r->sys.r13, r->sys.r14, r->sys.r15);

    panic ("Unhandled exception");
}

void Ec::handle_int (uintptr_t vector)
{
    panic ("Unexpected interrupt %#lx", vector);
}
