/*
 * Model-Specific Registers (MSR)
 *
 * Copyright (C) 2009-2011 Udo Steinberg <udo@hypervisor.org>
 * Economic rights: Technische Universitaet Dresden (Germany)
 *
 * Copyright (C) 2012-2013 Udo Steinberg, Intel Corporation.
 * Copyright (C) 2014 Udo Steinberg, FireEye, Inc.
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

#include "compiler.hpp"
#include "std.hpp"
#include "types.hpp"

class Msr final
{
    public:
        // MSRs starting with IA32_ are architectural
        enum class Reg64 : unsigned
        {
            IA32_EFER                       = 0xc0000080,   // LM
            IA32_STAR                       = 0xc0000081,   // LM
            IA32_LSTAR                      = 0xc0000082,   // LM
            IA32_FMASK                      = 0xc0000084,   // LM
            IA32_FS_BASE                    = 0xc0000100,   // LM
            IA32_GS_BASE                    = 0xc0000101,   // LM
            IA32_KERNEL_GS_BASE             = 0xc0000102,   // LM
        };

        static auto read (Reg64 msr)
        {
            uint32_t hi, lo;
            asm volatile ("rdmsr" : "=d" (hi), "=a" (lo) : "c" (msr));
            return static_cast<uint64_t>(hi) << 32 | lo;
        }

        static void write (Reg64 msr, uint64_t val)
        {
            asm volatile ("wrmsr" : : "d" (static_cast<uint32_t>(val >> 32)), "a" (static_cast<uint32_t>(val)), "c" (msr));
        }
};
