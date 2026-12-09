/*
 * Initialization Code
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

#include "buddy.hpp"
#include "compiler.hpp"
#include "cr.hpp"
#include "ec.hpp"
#include "extern.hpp"
#include "gdt.hpp"
#include "idt.hpp"
#include "kmem.hpp"
#include "msr.hpp"
#include "multiboot.hpp"
#include "pic.hpp"
#include "stdio.hpp"
#include "tss.hpp"

extern "C" void init()
{
    Buddy::init();

    // Call static constructors
    for (auto func { CTORS_S }; func != CTORS_E; (*func++)()) ;

    Console::init();

    // Now we're ready to talk to the world
    printf ("\nNOVA Microhypervisor #%07lx (%s): %s %s [%s]\n\n", reinterpret_cast<uintptr_t>(&GIT_VER), ARCH, __DATE__, __TIME__, COMPILER_STRING);

    Gdt::build();
    Tss::build();
    Idt::build();

    Gdt::load();
    Tss::load();
    Idt::load();

    // Remap and mask all legacy interrupts
    Pic::init();

    // Setup SYSCALL/SYSRET
    // AMD requires SS.RPL = STAR[49:48] = 3 for SYSRET and SS.RPL = STAR[33:32] = 0 for SYSCALL
    Msr::write (Msr::Reg64::IA32_STAR,  static_cast<uint64_t>(SEL_KERN_DATA | 3) << 48 | static_cast<uint64_t>(SEL_KERN_CODE) << 32);
    Msr::write (Msr::Reg64::IA32_LSTAR, reinterpret_cast<uintptr_t>(&entry_sys));
    Msr::write (Msr::Reg64::IA32_FMASK, RFL_VIP | RFL_VIF | RFL_AC | RFL_VM | RFL_RF | RFL_NT | RFL_IOPL | RFL_DF | RFL_IF | RFL_TF);
}

extern "C" [[noreturn]] void bootstrap()
{
    // Unmap the identity mapping of the load section (used only during
    // boot); the lower half of the address space belongs to user space
    Kmem::phys_to_ptr<uintptr_t> (Cr::get_cr3())[0] = 0;
    Cr::set_cr3 (Cr::get_cr3());

    // Setup execution context for a new "task"
    Ec::current = new Ec (Ec::root_invoke, Multiboot::p1);

    Ec::current->make_current(); // Switch context to our new "task"
}
