/*
 * Multiboot Definitions (v1, v2)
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

#define MULTIBOOT_V1_HEADER         0x1badb002
#define MULTIBOOT_V1_LOADER         0x2badb002

#ifndef __ASSEMBLER__

#include "compiler.hpp"
#include "macros.hpp"
#include "types.hpp"

/*
 * Multiboot v1 Information Structure (passed by the boot loader)
 */
struct Multiboot final
{
    enum Flags : uint32_t
    {
        MEMORY      = BIT (0),
        BOOT_DEVICE = BIT (1),
        CMDLINE     = BIT (2),
        MODULES     = BIT (3),
        MEMORY_MAP  = BIT (6),
    };

    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_len;
    uint32_t mmap_addr;

    // Boot parameters stored by the startup code (must be in a non-BSS section)
    SEC_DATA static inline constinit uintptr_t p0 asm ("multiboot_p0")  { 0 };  // Magic value
    SEC_DATA static inline constinit uintptr_t p1 asm ("multiboot_p1")  { 0 };  // Physical address of Multiboot
};

/*
 * Multiboot v1 Module Descriptor
 */
struct Multiboot_module final
{
    uint32_t mod_start;
    uint32_t mod_end;
    uint32_t cmdline;
    uint32_t reserved;
};

#endif
