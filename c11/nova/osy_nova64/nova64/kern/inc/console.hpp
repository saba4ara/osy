/*
 * Generic Console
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

#include <stdarg.h>
#include "compiler.hpp"
#include "macros.hpp"
#include "types.hpp"

/*
 * Kernel Console (serial port)
 */
class Console final
{
    private:
        enum class Mode
        {
            FLAGS       = 0,
            WIDTH       = 1,
            PRECS       = 2,
        };

        enum Flags
        {
            SIGNED      = BIT (0),
            ALT_FORM    = BIT (1),
            ZERO_PAD    = BIT (2),
        };

        // I/O port of the serial port; initialized from the BIOS data area by the startup code
        static port_t base asm ("__serial_base");

        static void putc (char);

        static void print_num (uint64_t, unsigned, unsigned, unsigned);
        static void print_str (char const *, unsigned, unsigned);

    public:
        static void init();

        FORMAT (1,0)
        static void vprintf (char const *, va_list);
};
