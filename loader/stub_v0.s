/* Classic Lantern loader v0 for the Nikon D600, firmware B 1.04 (diagnostic entry point).
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   Entered from 0x3CBCB8 (the "Load settings" routine) through LDI:32/JMP.
   If A:\D600APP.BIN exists and is valid ("D6AP" header), it is loaded into BUF and run.
   Otherwise everything is left untouched and the normal settings load continues. */
 .equ CF_open,   0x0016E214
 .equ CF_close,  0x0016E24C
 .equ CF_read,   0x0016E2B0
 .equ CF_stat,   0x0016E4C0
 .equ BUF,       0xDF81A580
 .equ RESUME,    0x003CBCC0
 .equ MAXSZ,     0x96000
 .equ MAGIC,     0x44364150        /* "D6AP" */

 .text
 .global _start
_start:
 st rp,@-r15
 stm0 (r4,r5,r6,r7)
 stm1 (r8,r9,r10,r11)
 enter #0x224

 /* CF_stat(name, R14-0x220): 0 if it exists; size at R14-0x0C */
 ldi:32 #name,r4
 ldi:32 #-0x220,r5
 add r14,r5
 ldi:32 #CF_stat,r12
 call @r12
 cmp #0,r4
 bne normal
 ld @(r14,-12),r9
 ldi:8 #20,r1
 cmp r1,r9
 bc normal
 ldi:20 #MAXSZ,r1
 cmp r1,r9
 bhi normal

 /* fd = CF_open(name, 0, 0) */
 ldi:32 #name,r4
 ldi:8 #0,r5
 ldi:8 #0,r6
 ldi:32 #CF_open,r12
 call @r12
 cmp #0,r4
 blt normal
 mov r4,r8

 /* err = CF_read(fd, BUF, size, &read); CF_close(fd) */
 ldi:8 #0,r0
 st r0,@(r14,-4)
 mov r8,r4
 ldi:32 #BUF,r5
 mov r9,r6
 mov r14,r7
 add2 #-4,r7
 ldi:32 #CF_read,r12
 call @r12
 mov r4,r10
 mov r8,r4
 ldi:32 #CF_close,r12
 call @r12
 cmp #0,r10
 bne normal
 ld @(r14,-4),r0
 cmp r0,r9
 bne normal

 /* header: +0 MAGIC, +4 length, +8 word sum, +12 reserved, +16 code */
 ldi:32 #BUF,r10
 ld @r10,r0
 ldi:32 #MAGIC,r1
 cmp r1,r0
 bne normal
 mov r10,r11
 add #4,r11
 ld @r11,r2
 add #4,r11
 ld @r11,r3
 mov r2,r0
 ldi:8 #16,r1
 add r1,r0
 cmp r0,r9
 bne normal
 ldi:8 #3,r1
 and r2,r1
 cmp #0,r1
 bne normal
 ldi:8 #0,r1
 mov r10,r11
 ldi:8 #16,r0
 add r0,r11
sumloop:
 cmp #0,r2
 beq sumdone
 ld @r11,r0
 add r0,r1
 add #4,r11
 add2 #-4,r2
 bra sumloop
sumdone:
 cmp r3,r1
 bne normal

 /* flush caches (data: 0x3E3 like the firmware does; instructions: ICHCR.FLSH) */
 ldi:20 #0x3e3,r0
 borl #2,@r0
 ldi:20 #0x3e7,r0
 borl #2,@r0

 /* run the module: R4 = BUF */
 mov r10,r4
 mov r10,r12
 ldi:8 #16,r0
 add r0,r12
 call @r12

 /* leave "Load settings" without loading them, returning 0 */
 leave
 ldm1 (r8,r9,r10,r11)
 addsp #16
 ld @r15+,rp
 ldi:8 #0,r4
 ret

normal:
 leave
 ldm1 (r8,r9,r10,r11)
 ldm0 (r4,r5,r6,r7)
 ld @r15+,rp
 /* the 4 original instructions at 0x3CBCB8 */
 st r8,@-r15
 st rp,@-r15
 enter #0x224
 ldi:8 #4,r0
 ldi:32 #RESUME,r12
 jmp @r12

 .balign 4
name: .asciz "A:\\D600APP.BIN"
 .balign 4
