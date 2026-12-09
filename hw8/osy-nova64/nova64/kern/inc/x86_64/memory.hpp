/*
 * Virtual-Memory Layout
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

#include "alignment.hpp"

#define LOAD_ADDR       ALIGNMENT_ADDR (ALIGNMENT_NOVA)

#define PTE_BPL         9
#define PAGE_BITS       12
#define LEVL_BITS(L)    ((L) * PTE_BPL + PAGE_BITS)
#define PAGE_SIZE(L)    BITN (LEVL_BITS (L))
#define OFFS_MASK(L)    (PAGE_SIZE (L) - 1)

#define VIRT_ADDR(L3,L2,L1,L0)  (VALN_SHIFT (0xffff, LEVL_BITS (4)) | VALN_SHIFT (L3, LEVL_BITS (3)) | VALN_SHIFT (L2, LEVL_BITS (2)) | VALN_SHIFT (L1, LEVL_BITS (1)) | VALN_SHIFT (L0, LEVL_BITS (0)))

// User Area: 0 ... USER_ADDR
#define USER_ADDR       VALN_SHIFT (1, LEVL_BITS (4) - 1)       // 128T (end of canonical lower half)
#define USER_STACK_TOP  (USER_ADDR - PAGE_SIZE (0))             // Initial user stack pointer (guard page above)

// Kernel Area
#define MMAP_CPU_DATA   VIRT_ADDR (511, 510, 511, 511)          //   4K (unused, needed by Kmem::loc_to_glb)
#define REMAP_ADDR      VIRT_ADDR (511, 510, 496,   0)          //   4M temporary mapping of physical memory
#define LINK_ADDR       VIRT_ADDR (511, 510,   0,   0)          // 896M kernel image and memory pool
#define MMAP_GLB_CPUS   VIRT_ADDR (511, 509,   0,   0)          //   1G (unused, needed by Kmem::loc_to_glb)

#define OFFSET          (LINK_ADDR - LOAD_ADDR)
