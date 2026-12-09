#include "ec.hpp"
#include "ptab.hpp"
#include "buddy.hpp"
#include "kmem.hpp"
#include <cstring>

typedef enum {
    sys_print      = 1,
    sys_sum        = 2,
    sys_break      = 3,
    sys_thr_create = 4,
    sys_thr_yield  = 5,
} Syscall_numbers;

// args: start & end virtual adresses
static void unmap_and_free_range(uintptr_t start_va, uintptr_t end_va) {
    uintptr_t const page_size = PAGE_SIZE(0);

    for (uintptr_t va = start_va; va < end_va; va += page_size) {
        uintptr_t const pte = Ptab::get_mapping(va);
        if (pte & Ptab::PRESENT) {
            uintptr_t const phys = pte & Ptab::ADDR_MASK;
            Ptab::insert_mapping(va, 0, 0);
            Buddy::free(Kmem::phys_to_ptr<uint8_t>(phys));
        }
    }
}

static uintptr_t do_sys_break(uintptr_t address, uintptr_t break_min, uintptr_t &break_current) {
    uintptr_t const old_break = break_current;

    // if called with arg 0
    if (address == 0) return old_break;

    // checking if the adress is valid
    constexpr uintptr_t max_break = USER_STACK_TOP - PAGE_SIZE(0);
    if (address < break_min || address > max_break) return 0;

    if (address == old_break) return old_break;



    uintptr_t const page_size = PAGE_SIZE(0);
    uintptr_t const old_mapped_end = aligned_up(page_size, old_break); // aligns old_break to page_size value
    uintptr_t const new_mapped_end = aligned_up(page_size, address);

    if (address > old_break) {
        constexpr uintptr_t page_attr = Ptab::PRESENT | Ptab::RW | Ptab::NX | Ptab::USER;

        for (uintptr_t va = old_mapped_end; va < new_mapped_end; va += page_size) {
            void* page = Buddy::alloc(0, Buddy::Fill::BITS0);
            if (!page) {
                unmap_and_free_range(old_mapped_end, va);
                return 0;
            }

            if (!Ptab::insert_mapping(va, Kmem::ptr_to_phys(page), page_attr)) {
                Buddy::free(page);
                unmap_and_free_range(old_mapped_end, va);
                return 0;
            }
        }

        if (old_break < old_mapped_end) {
            uintptr_t const zero_end = (address < old_mapped_end) ? address : old_mapped_end;
            memset(reinterpret_cast<void*>(old_break), 0, zero_end - old_break);
        }
    } else {
        unmap_and_free_range(new_mapped_end, old_mapped_end);
    }

    break_current = address;
    return old_break;
}

static void do_sys_print(char const *buf, uintptr_t len)
{
    for (uintptr_t i = 0; i < len; i++)
        printf("%c", buf[i]);
}

void Ec::syscall_handler()
{
    // Get access to registers stored during entering the system - see
    // entry_sys in entry.S
    Sys_regs * r = current->sys_regs();
    Syscall_numbers number = static_cast<Syscall_numbers> (r->rax);

    switch (number) {
        case sys_break:
            r->rax = do_sys_break(r->rdi, Ec::break_min, Ec::break_current);
            break;
        case sys_print:
            do_sys_print(reinterpret_cast<char const *>(r->rdi), r->rsi);
            break;
        case sys_sum: {
            // Naprosto nepotřebné systémové volání na sečtení dvou čísel
            uintptr_t first_number = r->rdi;
            uintptr_t second_number = r->rsi;
            r->rax = first_number + second_number;
            break;
        }
        default:
            printf ("unknown syscall %d\n", number);
            break;
    };

    ret_user_sysret();
}
