/* Classic Lantern loader v1 (zoom-out button) for the Nikon D600, firmware B 1.04.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   In 3 places of the button task (0x1124D8, 0x112E48, 0x114A1A) the patch replaces the 8 bytes
     LDI:32 #0x9E3D280C,R12 ; ST R4,@R12
   with
     LDI:32 #key_hook,R12   ; CALL @R12
   key_hook first does that same store and then, preserving every register except R12,
   calls key_hook_c(button_map, R14). */
 .section .text.start,"ax"
 .global key_hook
key_hook:
 ldi:32 #0x9E3D280C,r12
 st r4,@r12
 st rp,@-r15
 stm0 (r0,r1,r2,r3,r4,r5,r6,r7)
 stm1 (r8,r9,r10,r11,r13)
 st mdh,@-r15
 st mdl,@-r15
 mov r14,r5
 ldi:32 #key_hook_c,r12
 call @r12
 ld @r15+,mdl
 ld @r15+,mdh
 ldm1 (r8,r9,r10,r11,r13)
 ldm0 (r0,r1,r2,r3,r4,r5,r6,r7)
 ld @r15+,rp
 ret

 .text
 .global flush_caches
flush_caches:
 ldi:20 #0x3e3,r0
 borl #2,@r0
 ldi:20 #0x3e7,r0
 borl #2,@r0
 ret
