#include "stdio.h"
#include "mem_alloc.h"
#include "string.h"
#include "syscall.h"

void *brk(void *address)
{
    return (void*)syscall2(3, (unsigned long)address);
}

int uninitialized_var;
int initialized_var = 42;

int main ()
{
    printf("Hello from NOVA userspace!\n");

    printf("Variables test: uninitialized_var=%d initialized_var=%d\n",
           uninitialized_var, initialized_var);

    /* 1. Початковий break та перевірка недопустимих меж */
    void *init_brk = brk(0);
    printf("1. Init break: %p\n", init_brk);

    void *res = brk((char *)init_brk - 1);
    printf("   Lower bound (< init_brk) -> %p (expected 0x0)\n", res);

    res = brk((void *)0x7fffffffe001UL);
    printf("   Upper bound (> 0x7fffffffe000) -> %p (expected 0x0)\n", res);

    printf("   Current break unchanged: %p\n", brk(0));

    /* 2. Виклик з поточною адресою (без змін) */
    res = brk(init_brk);
    printf("2. Same break -> %p (expected %p)\n", res, init_brk);

    /* 3. Виділення 4 сторінок (16 KiB) і перевірка занулення */
    void *brk_4p = (char *)init_brk + 4 * 0x1000UL;
    res = brk(brk_4p);
    printf("3. Expand +4 pages -> old=%p, cur=%p\n", res, brk(0));

    unsigned char *p = (unsigned char *)init_brk;
    int zero_ok = 1;
    for (unsigned long i = 0; i < 4 * 0x1000UL; i++) {
        if (p[i] != 0) {
            printf("   [FAIL] Non-zero byte at offset 0x%lx: 0x%x\n", i, p[i]);
            zero_ok = 0;
            break;
        }
    }
    if (zero_ok)
        printf("   [OK] All 4 newly allocated pages are zero-initialized\n");

    /* Заповнюємо виділену пам'ять маркером 0xAA */
    memset(p, 0xAA, 4 * 0x1000UL);

    /* 4. Зменшення break до нерівної адреси (як у прикладі завдання) */
    void *brk_mid1 = (char *)init_brk + 0x1555UL;
    res = brk(brk_mid1);
    printf("4. Shrink to +0x1555 -> old=%p, cur=%p\n", res, brk(0));

    /* 5. Розширення в межах тієї самої сторінки (+0x1555 -> +0x1666) */
    void *brk_mid2 = (char *)init_brk + 0x1666UL;
    res = brk(brk_mid2);
    printf("5. Expand in same page to +0x1666 -> old=%p, cur=%p\n", res, brk(0));

    int partial_ok = 1;
    for (unsigned long i = 0; i < 0x1555UL; i++) {
        if (p[i] != 0xAA) {
            printf("   [FAIL] Old data corrupted at 0x%lx: 0x%x\n", i, p[i]);
            partial_ok = 0;
            break;
        }
    }
    for (unsigned long i = 0x1555UL; i < 0x1666UL; i++) {
        if (p[i] != 0) {
            printf("   [FAIL] Re-expanded byte not zeroed at 0x%lx: 0x%x\n", i, p[i]);
            partial_ok = 0;
            break;
        }
    }
    if (partial_ok)
        printf("   [OK] Old data preserved and gap [0x1555, 0x1666) zeroed\n");

    /* 6. Розширення через межу сторінки (+0x1666 -> +0x3000) */
    void *brk_3p = (char *)init_brk + 0x3000UL;
    brk(brk_3p);
    int tail_ok = 1;
    for (unsigned long i = 0x1666UL; i < 0x3000UL; i++) {
        if (p[i] != 0) {
            printf("   [FAIL] Cross-page gap not zeroed at 0x%lx: 0x%x\n", i, p[i]);
            tail_ok = 0;
            break;
        }
    }
    if (tail_ok)
        printf("6. [OK] Cross-page expansion zeroed [0x1666, 0x3000)\n");

    /* 7. Тест на вичерпання пам'яті (OOM) та атомарний відкат */
    void *oom_addr = (char *)init_brk + 200UL * 1024 * 1024; /* 200 MiB > 128 MiB QEMU */
    res = brk(oom_addr);
    printf("7. OOM request (200 MiB) -> %p (expected 0x0), cur=%p\n", res, brk(0));

    int oom_data_ok = 1;
    for (unsigned long i = 0; i < 0x1555UL; i++) {
        if (p[i] != 0xAA) {
            oom_data_ok = 0;
            break;
        }
    }
    if (res == 0 && brk(0) == brk_3p && oom_data_ok)
        printf("   [OK] Rollback succeeded, break and existing data intact\n");
    else
        printf("   [FAIL] Rollback check failed\n");

    /* 8. Повне повернення до початкового break та повторне виділення */
    brk(init_brk);
    printf("8. Reset to init_brk -> cur=%p\n", brk(0));
    brk((char *)init_brk + 2 * 0x1000UL);
    printf("   Re-allocate +2 pages -> cur=%p\n", brk(0));

    printf("ALL TESTS DONE!\n");

    while (1) ;
}
