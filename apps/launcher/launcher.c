/* Classic Lantern D600 app: launcher.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.

   Installed as D600MOD\D600APP.BIN, it loads several apps instead of one:
     - reads D600MOD\APPS.TXT: one file name per line, from the folder D600MOD\APPS
       (lines starting with # and empty lines are ignored; 8.3 names, up to 8 apps);
     - loads and runs each app exactly like the Classic Lantern loader does (same "D6MR" format and
       the same app_main(package, callback_slot) contract), so any app works unchanged here;
     - on every later long press of the zoom-out button, calls the long-press handler of each app
       that registered one, in the same order.
   Writes A:\LOGS\LAUNCHER.TXT with what it did. */
#include "d600.h"

#define MAX_APPS   8
#define MAX_SIZE   0x40000u
#define PKG_MAGIC  0x44364D52u          /* "D6MR" */
#define CB_MAGIC   0x44364342u          /* "D6CB" */

typedef u32 (*entry_t)(u32 pkg, u32 *cbslot);
typedef void (*cb_t)(u32 ev);

static u32 cbslots[MAX_APPS];           /* callback registered by each app (0 = none) */
static char names[MAX_APPS][13];
static u32 napps, presses;
static char logbuf[1024]; static char *lp;
static char listbuf[512];

static void ps(const char *s){ while (*s && lp < logbuf + sizeof logbuf - 2) *lp++ = *s++; }
static void pn(u32 v){ char t[12]; int n = 0; do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n && lp < logbuf + sizeof logbuf - 2) *lp++ = t[--n]; }
static void ph(u32 v){ for (int i = 7; i >= 0; i--){ u32 x = (v >> (i * 4)) & 15; if (lp < logbuf + sizeof logbuf - 2) *lp++ = (char)(x < 10 ? '0' + x : 'A' + x - 10); } }
static void nl(void){ ps("\r\n"); }
static void save_log(void){
    CF_mkdir("A:\\LOGS", 0);
    int fd = CF_create("A:\\LOGS\\LAUNCHER.TXT", 0);
    if (fd < 0) return;
    u32 d = 0; CF_write(fd, logbuf, (u32)(lp - logbuf), &d); CF_close(fd);
}
static int name_ok(const char *n){
    int len = 0, dot = -1;
    for (; n[len]; len++){
        char c = n[len];
        if (c == '.'){ if (dot >= 0) return 0; dot = len; continue; }
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0;
    }
    if (len == 0 || len > 12) return 0;
    if (dot < 0) return len <= 8;
    return dot >= 1 && dot <= 8 && len - dot - 1 >= 1 && len - dot - 1 <= 3;
}

/* Load and run one app; returns 0 if it ran, otherwise an error code for the log. */
static u32 run_app(const char *name, u32 *cbslot){
    char path[32]; char *p = path; const char *pre = "A:\\D600MOD\\APPS\\";
    while (*pre) *p++ = *pre++;
    while (*name) *p++ = *name++;
    *p = 0;
    u8 st[0x220];
    if (CF_stat(path, st) != 0) return 1;                               /* not found */
    u32 sz = *(u32 *)(st + 0x214);
    if (sz < 20 || sz > MAX_SIZE || (sz & 3)) return 2;                 /* bad size */
    u8 *m = (u8 *)cl_malloc(sz + 8);
    if (!m) return 3;                                                    /* no memory */
    u32 *pk = (u32 *)(((u32)m + 3) & ~3u);
    int fd = CF_open(path, 0, 0);
    if (fd < 0) return 4;
    u32 got = 0; int err = CF_read(fd, pk, sz, &got); CF_close(fd);
    if (err != 0 || got != sz) return 5;                                 /* read error */
    if (pk[0] != PKG_MAGIC || pk[1] + 16 != sz || pk[3] != 0) return 6;  /* not a D6MR app */
    u32 sum = 0, n = pk[1] >> 2;
    for (u32 i = 0; i < n; i++) sum += pk[4 + i];
    if (sum != pk[2]) return 7;                                          /* corrupt */
    flush_caches();
    *cbslot = 0;
    ((entry_t)(u32)(pk + 4))((u32)pk, cbslot);
    return 0;
}

static int cb_ok(u32 cb){
    if (!cb || (cb & 1)) return 0;
    if (!((cb >= 0x9E000000u && cb < 0xA0000000u) || (cb >= 0xDC000000u && cb < 0xE0000000u))) return 0;
    return *(volatile u32 *)(cb - 4) == CB_MAGIC;
}

int app_main(u32 pkg, u32 *cbslot){
    lp = logbuf;
    ps("Classic Lantern D600 launcher 1.0, loaded at "); ph(pkg); nl();
    u32 got = 0;
    int fd = CF_open("A:\\D600MOD\\APPS.TXT", 0, 0);
    if (fd < 0){ ps("no D600MOD\\APPS.TXT: nothing to load"); nl(); save_log(); CL_REGISTER_LONG_PRESS(cbslot); return 0; }
    if (CF_read(fd, listbuf, sizeof listbuf - 1, &got) != 0) got = 0;
    CF_close(fd);
    if (got > sizeof listbuf - 1) got = sizeof listbuf - 1;
    listbuf[got] = 0;
    char *s = listbuf;
    while (*s && napps < MAX_APPS){
        char *e = s; while (*e && *e != '\r' && *e != '\n') e++;
        char save = *e; *e = 0;
        char *a = s; while (*a == ' ' || *a == '\t') a++;
        char *z = a; while (*z) z++;
        while (z > a && (z[-1] == ' ' || z[-1] == '\t')) *--z = 0;
        if (*a && *a != '#'){
            ps(a); ps(": ");
            if (!name_ok(a)){ ps("invalid name (8.3, letters, digits, _ -)"); nl(); }
            else {
                char *d = names[napps]; const char *q = a; while (*q) *d++ = *q++; *d = 0;
                save_log();                      /* if this app freezes the camera, the log says which one */
                u32 r = run_app(a, &cbslots[napps]);
                static const char *msg[] = {"loaded", "not found in D600MOD\\APPS", "bad size", "no memory",
                                            "cannot open", "read error", "not a Classic Lantern app (D6MR)", "corrupt (checksum)"};
                ps(msg[r]);
                if (r == 0){ ps(cb_ok(cbslots[napps]) ? ", long-press handler registered" : ""); napps++; }
                nl();
            }
        }
        *e = save; s = e; while (*s == '\r' || *s == '\n') s++;
    }
    ps("apps running: "); pn(napps); nl();
    save_log();
    CL_REGISTER_LONG_PRESS(cbslot);
    return 0;
}

void app_on_long_press(u32 event){
    presses++;
    for (u32 i = 0; i < napps; i++){
        u32 cb = cbslots[i];
        if (cb_ok(cb)) ((cb_t)cb)(event);
    }
}
