/* Entry point of a relocatable "D6MR" module. Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   The loader calls it with
     R4 = address of the package (16-byte header; the code starts at R4+16)
     R5 = pointer to the callback slot (the module may store a function there)
     R6 = launcher context (only valid if it points to a cl_ctx with magic "CLAP"; see d600.h)
   It first relocates itself with its table (offsets of 32-bit words, 2-byte aligned) and then calls
   app_main(R4, R5, R6) without executing any instruction that was already patched. */
 .section .text.start,"ax"
 .global _start
_start:
 bra 1f
 nop
 .long 0                 /* +4: offset of the relocation table from _start (set by mkmod.sh) */
 .long 0                 /* +8: number of entries */
1:
 st rp,@-r15
 stm1 (r8,r9,r10,r11)
 st r6,@-r15             /* keep R6 (launcher context) for app_main */
 mov r4,r8               /* r8 = package */
 mov r5,r9               /* r9 = callback slot */
 mov r4,r10
 ldi:8 #16,r0
 add r0,r10              /* r10 = _start at run time */
 ldi:32 #_start,r11      /* link address (this instruction gets patched, but has already run) */
 ldi:32 #app_main,r12   /* same */
 sub r11,r12             /* r12 = app_main - _start */
 add r10,r12             /* r12 = app_main at run time */
 mov r10,r7
 sub r11,r7              /* r7 = delta = run time - link time */
 ldi:8 #4,r13
 ld @(r13,r10),r5        /* r5 = table offset */
 ldi:8 #8,r13
 ld @(r13,r10),r6        /* r6 = number of entries */
 add r10,r5              /* r5 = table at run time */
2:
 cmp #0,r6
 beq 3f
 ld @r5,r0               /* offset of the word */
 add r10,r0              /* r0 = address of the word */
 lduh @r0,r1
 lsl2 #0,r1             /* << 16 */
 mov r0,r2
 add #2,r2
 lduh @r2,r3
 or r3,r1
 add r7,r1
 sth r1,@r2
 lsr2 #0,r1             /* >> 16 */
 sth r1,@r0
 add #4,r5
 add2 #-1,r6
 bra 2b
3:
 ldi:20 #0x3e3,r0        /* flush data and instruction caches */
 borl #2,@r0
 ldi:20 #0x3e7,r0
 borl #2,@r0
 nop
 nop
 mov r8,r4
 mov r9,r5
 ld @r15+,r6
 call @r12
 ldm1 (r8,r9,r10,r11)
 ld @r15+,rp
 ret

 .text
/* Long-press callback trampoline. The loader only calls a callback whose preceding word is "D6CB". */
 .balign 4
 .long 0x44364342
 .global cl_callback
cl_callback:
 ldi:32 #app_on_long_press,r12
 jmp @r12
/* default handler, used if the app does not define app_on_long_press() */
 .weak app_on_long_press
app_on_long_press:
 ret
/* OS calls (uITRON, INT #0x40, function code in R12) */
 .global cl_dly_tsk              /* int cl_dly_tsk(u32 ms): sleep the current task */
cl_dly_tsk:
 ldi:8 #0xAB,r12
 extsb r12
 int #0x40
 mov r12,r4
 ret
 .global flush_caches
flush_caches:
 ldi:20 #0x3e3,r0
 borl #2,@r0
 ldi:20 #0x3e7,r0
 borl #2,@r0
 ret
