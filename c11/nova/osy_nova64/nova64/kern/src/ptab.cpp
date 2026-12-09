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

#include "buddy.hpp"
#include "cr.hpp"
#include "kmem.hpp"
#include "ptab.hpp"

/*
 * Find the page-table entry for virtual address virt at level l
 * (0 = 4K page table, 1 = 2M page directory, 2 = 1G PDPT, 3 = PML4)
 *
 * @param virt  Virtual address
 * @param l     Level of the returned entry
 * @param alloc Allocate missing intermediate page tables
 * @return      Pointer to the entry or nullptr
 */
uintptr_t *Ptab::walk (uintptr_t virt, unsigned l, bool alloc)
{
    auto table { Kmem::phys_to_ptr<uintptr_t> (Cr::get_cr3() & ADDR_MASK) };

    for (unsigned lev { 3 };; lev--) {

        auto const pte { table + (virt >> LEVL_BITS (lev) & (BIT (PTE_BPL) - 1)) };

        if (lev == l)
            return pte;

        if (!(*pte & PRESENT)) {

            if (!alloc)
                return nullptr;

            // Add the next-level page table
            auto const ptab { Buddy::alloc (0, Buddy::Fill::BITS0) };
            if (!ptab)
                return nullptr;

            *pte = Kmem::ptr_to_phys (ptab) | ACCESS | USER | RW | PRESENT;
        }

        // Superpages have no next-level page table
        if (*pte & SUPERPAGE)
            return nullptr;

        table = Kmem::phys_to_ptr<uintptr_t> (*pte & ADDR_MASK);
    }
}

bool Ptab::insert_mapping (uintptr_t virt, uintptr_t phys, uintptr_t attr)
{
    auto const pte { walk (virt, 0, true) };

    if (!pte)
        return false;

    *pte = (phys & ADDR_MASK) | (attr & ATTR_MASK);

    flush (virt);

    return true;
}

uintptr_t Ptab::get_mapping (uintptr_t virt)
{
    auto const pte { walk (virt, 0, false) };

    return pte ? *pte : 0;
}

void *Ptab::remap (uintptr_t phys)
{
    auto const base { phys & ~OFFS_MASK (1) };

    // Map two 2M superpages so that at least 2M are accessible after phys
    for (unsigned i { 0 }; i < 2; i++) {
        auto const virt { REMAP_ADDR + i * PAGE_SIZE (1) };
        *walk (virt, 1, true) = (base + i * PAGE_SIZE (1)) | DIRTY | ACCESS | SUPERPAGE | RW | PRESENT | NX;
        flush (virt);
    }

    return reinterpret_cast<void *>(REMAP_ADDR + (phys & OFFS_MASK (1)));
}
