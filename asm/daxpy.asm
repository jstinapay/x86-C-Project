section .text
global daxpy_asm

; Windows x64 arguments: a in xmm0, x in rdx, y in r8, z in r9.
; The return address and 32-byte shadow space precede n on the stack.
daxpy_asm:
    mov     rcx, [rsp + 40]
    test    rcx, rcx
    jz      .done
    xor     eax, eax

.loop:
    movsd   xmm1, xmm0
    mulsd   xmm1, [rdx + rax * 8]
    addsd   xmm1, [r8 + rax * 8]
    movsd   [r9 + rax * 8], xmm1

    inc     rax
    cmp     rax, rcx
    jb      .loop

.done:
    ret
