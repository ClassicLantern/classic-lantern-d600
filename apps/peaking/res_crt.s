/* Classic Lantern D600 peaking - resident entry points. Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   Counts Live View frames (interrupt entry 0x65) and wraps TftTask Update_Layer1 (0x1C7A8C). */
 .section .text.start,"ax"
 .global _res_header
_res_header:
 .long 0x5253444D
 .long 0x00160000
 .long res_ping
 .long res_prepare
 .long res_selftest
 .long res_hook
 .long res_cb
 .long g_cfgpath          /* [7] settings file path, set by the installer before res_prepare */
 .global irq_wrap
irq_wrap:                   /* offset 0x20 */
 st rp,@-r15
 ldi:32 #snap_irq,r12
 call @r12
 ld @r15+,rp
 ldi:32 #g_orig52,r12
 ld @r12,r12
 jmp @r12

/* Update_Layer1 wrapper: R4 = payload (payload[0] = descriptor). Preserves R4-R7 and jumps to the original */
 .global upd_wrap
upd_wrap:
 st rp,@-r15
 st r4,@-r15
 st r5,@-r15
 st r6,@-r15
 st r7,@-r15
 ldi:32 #on_update,r12
 call @r12
 ld @r15+,r7
 ld @r15+,r6
 ld @r15+,r5
 ld @r15+,r4
 ld @r15+,rp
 ldi:32 #0x001C7A8C,r12
 jmp @r12

 .balign 4
 .long 0x44364342          /* "D6CB": signature the loader checks before calling */
 .global res_cb
res_cb:                     /* long-press callback (R4 = 1) */
 ldi:32 #res_log,r12
 jmp @r12

 .text
 .global call_fn
call_fn:
 st rp,@-r15
 stm1 (r8,r9,r10,r11)
 call @r4
 ldm1 (r8,r9,r10,r11)
 ld @r15+,rp
 ret
 .global call_upd          /* int call_upd(void *payload, void *fn): test helper, calls upd_wrap with R4 */
call_upd:
 st rp,@-r15
 stm1 (r8,r9,r10,r11)
 call @r5
 ldm1 (r8,r9,r10,r11)
 ld @r15+,rp
 ret
 .global itron_dly_tsk        /* dly_tsk(ms) */
itron_dly_tsk:
 ldi:8 #0xAB,r12
 extsb r12
 int #0x40
 mov r12,r4
 ret
 .global itron_get_tim
itron_get_tim:
 ldi:8 #0xAC,r12
 extsb r12
 int #0x40
 mov r12,r4
 ret
