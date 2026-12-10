// AArch64 AAPCS64 entry probes. Preserve argument registers and return address.
// x16 is the intra-procedure-call scratch register used for the tail branch.
// Android's reserved x18 is never modified.
.text
.p2align 2
.macro FINDER_PROBE name, record, original, substitute=0
.global \name
.hidden \name
.type \name,%function
\name:
    sub sp, sp, #288
    stp x0, x1, [sp, #0]
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp x8, x9, [sp, #64]
    stp x10, x11, [sp, #80]
    stp x12, x13, [sp, #96]
    stp x14, x15, [sp, #112]
    stp x16, x17, [sp, #128]
    mrs x9, nzcv
    stp x30, x9, [sp, #144]
    stp q0, q1, [sp, #160]
    stp q2, q3, [sp, #192]
    stp q4, q5, [sp, #224]
    stp q6, q7, [sp, #256]
    mov x2, x30
    bl \record
    .if \substitute
    // The callback returns the unchanged or temporary x1 input pointer.
    str x0, [sp, #8]
    .endif
    ldp q6, q7, [sp, #256]
    ldp q4, q5, [sp, #224]
    ldp q2, q3, [sp, #192]
    ldp q0, q1, [sp, #160]
    ldp x30, x9, [sp, #144]
    msr nzcv, x9
    ldp x16, x17, [sp, #128]
    ldp x14, x15, [sp, #112]
    ldp x12, x13, [sp, #96]
    ldp x10, x11, [sp, #80]
    ldp x8, x9, [sp, #64]
    ldp x6, x7, [sp, #48]
    ldp x4, x5, [sp, #32]
    ldp x2, x3, [sp, #16]
    ldp x0, x1, [sp, #0]
    add sp, sp, #288
    adrp x16, \original
    ldr x16, [x16, :lo12:\original]
    br x16
.size \name, .-\name
.endm
FINDER_PROBE finder_setup_probe, finder_record_setup, finder_setup_origin
FINDER_PROBE finder_transform_probe, finder_record_transform, finder_transform_origin, 1
.section .note.GNU-stack,"",%progbits
