/* Classic Lantern D600 example app: "hello".
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   First long press of the zoom-out button: writes A:\LOGS\HELLO.TXT and registers a long-press handler.
   Every later long press rewrites the file with a counter. The app stays in memory until power-off. */
#include "d600.h"

static u32 presses;
static char buf[128];

static char *put(char *p, const char *s){ while (*s) *p++ = *s++; return p; }
static char *num(char *p, u32 v){ char t[12]; int n = 0; do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n) *p++ = t[--n]; return p; }

static void write_hello(void){
    char *p = buf;
    p = put(p, "Hello from Classic Lantern on the Nikon D600!\r\nlong presses: ");
    p = num(p, presses);
    p = put(p, ", clock: "); p = num(p, CL_CLOCK_MS); p = put(p, " ms\r\n");
    CF_mkdir("A:\\LOGS", 0);
    int fd = CF_create("A:\\LOGS\\HELLO.TXT", 0);
    if (fd < 0) return;
    u32 done = 0; CF_write(fd, buf, (u32)(p - buf), &done); CF_close(fd);
}

int app_main(u32 pkg, u32 *cbslot, const cl_ctx *ctx){
    (void)pkg; (void)ctx;
    presses = 1;
    write_hello();
    CL_REGISTER_LONG_PRESS(cbslot);
    return 0;
}

void app_on_long_press(u32 event){
    (void)event;
    presses++;
    write_hello();
}
