    .syntax unified
    .cpu cortex-m33
    .fpu softvfp
    .thumb

/*
 * TCB layout (16 x 32-bit words, non-FPU soft ABI):
 *   0..12: r0..r12
 *   13 (52): sp
 *   14 (56): lr
 *   15 (60): stack_base
 */

    .section .text.save_register_context
    .global save_register_context
    .type save_register_context, %function
save_register_context:
    str r4,  [r0, #16]
    str r5,  [r0, #20]
    str r6,  [r0, #24]
    str r7,  [r0, #28]
    str r8,  [r0, #32]
    str r9,  [r0, #36]
    str r10, [r0, #40]
    str r11, [r0, #44]
    str r12, [r0, #48]
    mov r1, sp
    str r1,  [r0, #52]
    mov r1, lr
    str r1,  [r0, #56]
    bx lr

    .section .text.restore_register_context
    .global restore_register_context
    .type restore_register_context, %function
restore_register_context:
    ldr r1,  [r0, #52]
    mov sp, r1
    ldr r4,  [r0, #16]
    ldr r5,  [r0, #20]
    ldr r6,  [r0, #24]
    ldr r7,  [r0, #28]
    ldr r8,  [r0, #32]
    ldr r9,  [r0, #36]
    ldr r10, [r0, #40]
    ldr r11, [r0, #44]
    ldr r12, [r0, #48]
    ldr r1,  [r0, #56]
    mov lr, r1
    ldr r1,  [r0, #4]
    ldr r2,  [r0, #8]
    ldr r3,  [r0, #12]
    ldr r0,  [r0, #0]
    bx lr

    .section .text.save_context
    .global save_context
    .type save_context, %function
save_context:
    str r4,  [r0, #16]
    str r5,  [r0, #20]
    str r6,  [r0, #24]
    str r7,  [r0, #28]
    str r8,  [r0, #32]
    str r9,  [r0, #36]
    str r10, [r0, #40]
    str r11, [r0, #44]
    str r12, [r0, #48]
    str r2,  [r0, #52]
    str r3,  [r0, #56]
    bx lr

    .section .text.swap_context
    .global swap_context
    .type swap_context, %function
swap_context:
    str r4,  [r0, #16]
    str r5,  [r0, #20]
    str r6,  [r0, #24]
    str r7,  [r0, #28]
    str r8,  [r0, #32]
    str r9,  [r0, #36]
    str r10, [r0, #40]
    str r11, [r0, #44]
    str r12, [r0, #48]
    mov r12, sp
    str r12, [r0, #52]
    mov r12, lr
    str r12, [r0, #56]

    ldr r12, [r1, #52]
    mov sp, r12
    ldr r4,  [r1, #16]
    ldr r5,  [r1, #20]
    ldr r6,  [r1, #24]
    ldr r7,  [r1, #28]
    ldr r8,  [r1, #32]
    ldr r9,  [r1, #36]
    ldr r10, [r1, #40]
    ldr r11, [r1, #44]
    ldr r12, [r1, #48]
    ldr r0,  [r1, #56]
    mov lr, r0
    ldr r0,  [r1, #0]
    ldr r2,  [r1, #8]
    ldr r3,  [r1, #12]
    ldr r1,  [r1, #4]
    bx lr
