.text
.global _start
_start:
    movabs  $stack_top, %rsp
    call    main
    ud2

.section .note.GNU-stack,"",@progbits
