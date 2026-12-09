/*
 * Multiboot Headers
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

#include "macros.hpp"
#include "multiboot.hpp"

/*
 * Multiboot v1 Header (must be within the first 8K of the image)
 */
.section .head
                        .balign 4

.Lmb1:                  .long   MULTIBOOT_V1_HEADER                     // Magic
                        .long   BIT (0)                                 // Flags: Page-align modules
                        .long  -BIT (0) - MULTIBOOT_V1_HEADER           // Checksum
