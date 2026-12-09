/*
 * Register File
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

#pragma once

#include "arch.hpp"
#include "selectors.hpp"
#include "types.hpp"

/*
 * General-Purpose Registers (in the order pushed by SAVE_GPR, see entry.hpp)
 */
struct Sys_regs
{
    uintptr_t   rax {};
    uintptr_t   rcx {};
    uintptr_t   rdx {};
    uintptr_t   rbx {};
    uintptr_t   rbp {};
    uintptr_t   rsi {};
    uintptr_t   rdi {};
    uintptr_t   r8  {};
    uintptr_t   r9  {};
    uintptr_t   r10 {};
    uintptr_t   r11 {};
    uintptr_t   r12 {};
    uintptr_t   r13 {};
    uintptr_t   r14 {};
    uintptr_t   r15 {};
};

static_assert (__is_standard_layout (Sys_regs) && sizeof (Sys_regs) == __SIZEOF_POINTER__ * 15);

/*
 * Register state saved on kernel entry
 *
 * err ... ss is the frame pushed by the CPU on exceptions and interrupts
 * (err and vec are pushed by the entry code).
 */
struct alignas (16) Exc_regs
{
    Sys_regs    sys;
    uintptr_t   err {};
    uintptr_t   vec {};
    uintptr_t   rip {};
    uintptr_t   cs  { SEL_USER_CODE };
    uintptr_t   rfl { RFL_IF | RFL_1 };
    uintptr_t   rsp {};
    uintptr_t   ss  { SEL_USER_DATA };

    // User RIP/RSP for SYSRET (stored by SYSCALL and entry_sys)
    auto &ip() { return sys.rcx; }
    auto &sp() { return sys.r11; }

    // CPL0/1/2 (supervisor) CPL3 (user)
    bool user() const { return (cs & 3) == 3; }
};

static_assert (__is_standard_layout (Exc_regs) && sizeof (Exc_regs) == __SIZEOF_POINTER__ * 22);
