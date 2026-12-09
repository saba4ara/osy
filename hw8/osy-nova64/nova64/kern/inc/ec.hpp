/*
 * Execution Context (EC)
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

#pragma once

#include "buddy.hpp"
#include "compiler.hpp"
#include "regs.hpp"
#include "tss.hpp"

class Ec final
{
    private:
        Exc_regs    regs;           // User register state (must be 16-byte aligned, see make_current)
        void        (*cont)();      // Continuation (where to continue when the EC is scheduled)

        // Minimal and current break address (shared by all execution contexts)
        static uintptr_t break_min, break_current;

        [[noreturn]] static void handle_exc (Exc_regs *) asm ("exc_handler");

        [[noreturn]] static void handle_int (uintptr_t) asm ("int_handler");

        ALWAYS_INLINE
        inline Sys_regs *sys_regs() { return &regs.sys; }

        ALWAYS_INLINE
        inline Exc_regs *exc_regs() { return &regs; }

    public:
        static Ec * current;    // Currently running execution context

        explicit Ec (void (*)(), uintptr_t = 0);

        // Switch to this execution context
        [[noreturn]] ALWAYS_INLINE
        inline void make_current()
        {
            current = this;

            // Kernel entries from user mode save the user state into regs
            Tss::run.rsp[0] = reinterpret_cast<uintptr_t>(exc_regs() + 1);

            asm volatile ("lea DSTK_TOP, %%rsp;"
                          "jmp *%0"
                          : : "r" (cont) : "memory"); UNREACHED;
        }

        [[noreturn]] HOT
        static void ret_user_sysret();

        [[noreturn]]
        static void ret_user_iret() asm ("ret_user_iret");

        [[noreturn]]
        static void root_invoke();

        [[noreturn]] HOT
        static void syscall_handler() asm ("syscall_handler");

        ALWAYS_INLINE
        static inline void *operator new (size_t) { return Buddy::alloc (0, Buddy::Fill::BITS0); }

        ALWAYS_INLINE
        static inline void operator delete (void *ptr) { Buddy::free (ptr); }
};

static_assert (sizeof (Ec) <= PAGE_SIZE (0));
