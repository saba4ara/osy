#include "ec.hpp"
#include "ptab.hpp"
#include "buddy.hpp"
#include "kmem.hpp"
#include "string.hpp"
#include "stdio.hpp"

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
            Buddy::free(Kmem::phys_to_ptr<void>(phys));
        }
    }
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
