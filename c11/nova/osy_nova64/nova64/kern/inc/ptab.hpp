/*
 * Simple Page Table Manipulation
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

#include "macros.hpp"
#include "memory.hpp"
#include "types.hpp"

/*
 * All address spaces (kernel and user) share one 4-level page table
 * (the boot page table). User space lives in the lower half.
 */
class Ptab final
{
    private:
        static uintptr_t *walk (uintptr_t, unsigned, bool);

    public:
        // Page-table entry attributes
        enum : uintptr_t
        {
            PRESENT     = BIT64  (0),
            RW          = BIT64  (1),
            USER        = BIT64  (2),
            ACCESS      = BIT64  (5),
            DIRTY       = BIT64  (6),
            SUPERPAGE   = BIT64  (7),
            GLOBAL      = BIT64  (8),
            NX          = BIT64 (63),
        };

        static constexpr uintptr_t ATTR_MASK { NX | OFFS_MASK (0) };
        static constexpr uintptr_t ADDR_MASK { BIT64_RANGE (51, 12) };

        // Map 4K page at virt to phys
        static bool insert_mapping (uintptr_t virt, uintptr_t phys, uintptr_t attr);

        // Return the page-table entry for virt (0 if not mapped)
        static uintptr_t get_mapping (uintptr_t virt);

        // Temporarily map physical memory at phys (at least 2M) and return its virtual address
        static void *remap (uintptr_t phys);

        // Flush TLB entry for virt
        static void flush (uintptr_t virt) { asm volatile ("invlpg %0" : : "m" (*reinterpret_cast<char *>(virt)) : "memory"); }
};
