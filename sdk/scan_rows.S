/* Build-time private Citro3D ARM11 specialization. .org labels represent byte offsets
 * in the exact original C3D_UpdateUniforms text; the isolated stage copies only the
 * branch at 0x80, the branch at 0x100 and the appended text/literal starting at 0x290.
 * Never assemble this as a freestanding replacement, or write an installed library. */
.syntax unified
.arm
.cpu mpcore
.section .text.dd_local_scan,"ax",%progbits
.balign 4
.Lbase:
.org 0x74
.Lorig_byte:
.org 0x80
    beq .Lskip
.org 0x84
.Lorig_nonzero:
.org 0x100
    b .Lsmallflags
.org 0x104
.Lorig_memset:
.org 0x120
.Lorig_continue:
.org 0x128
.Lorig_end:
.org 0x278
.Lever_literal:
.org 0x290
/* Original zero flag already advanced r5 to the next logical row; r6 is the
 * selected shader bank (96 bytes). Preserve all previous byte positions by masking
 * the first aligned word. Any nonzero flag, including non-1 patterns, is pending. */
.Lskip:
    cmp r5,#96
    beq .Lorig_end
    and r0,r5,#3
    bic r1,r5,#3
    ldr r2,[r6,r1]
    mov r0,r0,lsl #3
    movs r2,r2,lsr r0
    bne .Lhave
    add r5,r1,#4
    cmp r5,#96
    beq .Lorig_end
/* This path starts at a word-aligned row. Read a 16-byte burst only at 0..80;
 * 84..92 use a single aligned word. The stock code overwrites r0-r3/ip at both joins.
 * No FX, bool/int or graphics writes belong to this search. */
.Lword:
    cmp r5,#80
    bhi .Lsmall
    add ip,r6,r5
    ldmia ip,{r0-r3}
    orr ip,r0,r1
    orr ip,ip,r2
    orrs ip,ip,r3
    bne .Lchoose
    add r5,r5,#16
    cmp r5,#96
    bne .Lword
    b .Lorig_end
.Lchoose:
    cmp r0,#0
    movne r2,r0
    bne .Lhave
    add r5,r5,#4
    cmp r1,#0
    movne r2,r1
    bne .Lhave
    add r5,r5,#4
    cmp r2,#0
    bne .Lhave
    add r5,r5,#4
    mov r2,r3
    b .Lhave
.Lsmall:
    ldr r2,[r6,r5]
    cmp r2,#0
    beq .Lempty
.Lhave:
    rev r2,r2
    clz r2,r2
    add r5,r5,r2,lsr #3
    ldrb r2,[r6,r5]
    cmp r2,#0
    b .Lorig_nonzero
.Lempty:
    add r5,r5,#4
    cmp r5,#96
    bne .Lword
    b .Lorig_end

/* Enter only after the original GPUCMD calls completed, with 1<=r7<=96,
 * r3 = first dirty flag address, fp = original row + bank displacement.
 * First write all zero bytes of that exact original range, then all one bytes in
 * its corresponding ever-dirty range. No asynchronous audio/render worker owns these. */
.Lsmallflags:
    cmp r7,#4
    mov r0,r3
    bls .Ltiny

    mov r4,r7
    mov r1,#0
    bl .Lfill96
    ldr r3,.Lever_literal
    add r0,r3,fp
    mov r4,r7
    ldr r1,.Lonebytes
    bl .Lfill96
    b .Lorig_continue
.Ltiny:
    mov r1,#0
    strb r1,[r0]
    cmp r7,#1
    strbhi r1,[r0,#1]
    cmp r7,#3
    strbhs r1,[r0,#2]
    strbhi r1,[r0,#3]
    ldr r3,.Lever_literal
    add r0,r3,fp
    mov r1,#1
    strb r1,[r0]
    cmp r7,#1
    strbhi r1,[r0,#1]
    cmp r7,#3
    strbhs r1,[r0,#2]
    strbhi r1,[r0,#3]
    b .Lorig_continue

/* Only used for 5..96 bytes. At most 3 leading byte stores reach alignment.
 * Then 16/8/4-byte stores and a 0..3-byte tail; no access crosses the requested range.
 * Same original enclosing stack frame and callee-saved register epilogue. */
.Lfill96:
    tst r0,#3
    beq .Laligned
.Lalignbytes:
    strb r1,[r0],#1
    sub r4,r4,#1
    tst r0,#3
    bne .Lalignbytes
.Laligned:
    mov r2,r1
    mov r3,r1
    mov ip,r1
    cmp r4,#16
    blo .Ltail
.Lsixteen:
    stmia r0!,{r1-r3,ip}
    sub r4,r4,#16
    cmp r4,#16
    bhs .Lsixteen
.Ltail:
    cmp r4,#8
    stmiahs r0!,{r1,r2}
    subhs r4,r4,#8
    cmp r4,#4
    strhs r1,[r0],#4
    subhs r4,r4,#4
    cmp r4,#1
    strbhs r1,[r0]
    strbhi r1,[r0,#1]
    cmp r4,#3
    strbeq r1,[r0,#2]
    bx lr
.balign 4
.Lonebytes:
    .word 0x01010101
