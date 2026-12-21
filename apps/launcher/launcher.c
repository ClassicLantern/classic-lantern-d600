/* Classic Lantern D600 app: launcher.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.

   Installed as D600MOD\D600APP.BIN (the file the Classic Lantern loader runs). It loads every app
   found in the folder APPS at the root of the card:

     APPS\PEAKING\PEAKING.BIN     each app in its own folder; the program has the folder's name
     APPS\PEAKING\PEAKING.TXT     plus any files of its own

   Folders are loaded in alphabetical order, up to 8 apps. A folder without its .BIN is skipped
   (rename PEAKING.BIN to disable an app). Optionally, APPS\APPS.TXT lists the folders to load, one
   per line, in that order (# starts a comment); if it exists, only those are loaded.
   Each app is loaded exactly like the Classic Lantern loader does (same "D6MR" format and contract)
   and also gets a context with its folder (app_main's third argument). Later long presses of the
   zoom-out button are passed to every app that registered a handler, in the same order.
   Writes A:\LOGS\LAUNCHER.TXT with everything it saw and did. */
#include "d600.h"

#define MAX_APPS   8
#define MAX_SIZE   0x40000u
#define PKG_MAGIC  0x44364D52u          /* "D6MR" */
#define CB_MAGIC   0x44364342u          /* "D6CB" */

typedef u32 (*entry_t)(u32 pkg, u32 *cbslot, const cl_ctx *ctx);
typedef void (*cb_t)(u32 ev);

static u32 cbslots[MAX_APPS];           /* long-press handler registered by each app (0 = none) */
static char dirs[MAX_APPS][24];         /* "A:\APPS\NAME" of each app, kept for its context */
static cl_ctx ctxs[MAX_APPS];
static char found[MAX_APPS][9];         /* folder names to load */
static u32 nfound, napps;
static char logbuf[2048]; static char *lp;
static char listbuf[512];
static u8 ent[0x220];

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
static char up(char c){ return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }
/* folder name: 1-8 characters A-Z 0-9 _ - (no dot) */
static int folder_ok(const char *n){
    int len = 0;
    for (; n[len]; len++){
        char c = up(n[len]);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0;
    }
    return len >= 1 && len <= 8;
}
static int str_lt(const char *a, const char *b){ while (*a && *a == *b){ a++; b++; } return (u8)*a < (u8)*b; }
static void add_found(const char *n){
    if (nfound >= MAX_APPS) return;
    for (u32 i = 0; i < nfound; i++){ const char *a = found[i], *b = n; while (*a && up(*a) == up(*b)){ a++; b++; } if (!*a && !*b) return; }
    char *d = found[nfound++]; while (*n) *d++ = up(*n++); *d = 0;
}
static void sort_found(void){
    for (u32 i = 1; i < nfound; i++)
        for (u32 j = i; j > 0 && str_lt(found[j], found[j - 1]); j--){
            char t[9]; for (int k = 0; k < 9; k++){ t[k] = found[j][k]; found[j][k] = found[j - 1][k]; found[j - 1][k] = t[k]; }
        }
}

/* Folders listed in APPS\APPS.TXT; returns 1 if the file exists. */
static int read_list(void){
    u32 got = 0;
    int fd = CF_open("A:\\APPS\\APPS.TXT", 0, 0);
    if (fd < 0) return 0;
    if (CF_read(fd, listbuf, sizeof listbuf - 1, &got) != 0) got = 0;
    CF_close(fd);
    if (got > sizeof listbuf - 1) got = sizeof listbuf - 1;
    listbuf[got] = 0;
    ps("APPS\\APPS.TXT found: loading only the folders it lists"); nl();
    char *s = listbuf;
    while (*s){
        char *e = s; while (*e && *e != '\r' && *e != '\n') e++;
        char save = *e; *e = 0;
        char *a = s; while (*a == ' ' || *a == '\t') a++;
        char *z = a; while (*z) z++;
        while (z > a && (z[-1] == ' ' || z[-1] == '\t')) *--z = 0;
        if (*a && *a != '#'){
            if (folder_ok(a)) add_found(a);
            else { ps("  "); ps(a); ps(": invalid folder name (1-8 letters, digits, _ -)"); nl(); }
        }
        *e = save; s = e; while (*s == '\r' || *s == '\n') s++;
    }
    return 1;
}

/* Every folder inside A:\APPS. */
static void scan_folder(void){
    u32 dir = 0;
    int r = CF_opendir("A:\\APPS", &dir);
    if (r != 0){ ps("no APPS folder at the root of the card (opendir "); ph((u32)r); ps(")"); nl(); return; }
    ps("folders in APPS:"); nl();
    for (u32 guard = 0; guard < 256; guard++){
        for (u32 i = 0; i < sizeof ent; i++) ent[i] = 0;
        r = CF_readdir(dir, ent);
        if (r == CL_DIR_END) break;
        if (r < 0){ ps("  readdir error "); ph((u32)r); nl(); break; }
        const char *n = (const char *)ent; u32 attr = ent[0x20E];
        if (n[0] == '.') continue;                      /* "." and ".." */
        ps("  "); ps(n); ps(attr & CL_ATTR_DIR ? " (folder)" : " (file, ignored)");
        if (attr & CL_ATTR_DIR){
            if (!folder_ok(n)) ps(": invalid folder name, ignored");
            else if (nfound >= MAX_APPS) ps(": ignored, already 8 apps");
            else add_found(n);
        }
        nl();
    }
    CF_closedir(dir);
    sort_found();
}

/* Load and run one app; returns 0 if it ran, otherwise an error code for the log. */
static u32 run_app(u32 k){
    char path[40]; char *p = path, *d = dirs[k]; const char *s;
    for (s = "A:\\APPS\\"; *s; ) *d++ = *s++;
    for (s = found[k]; *s; ) *d++ = *s++;
    *d = 0;
    for (s = dirs[k]; *s; ) *p++ = *s++;
    *p++ = '\\';
    for (s = found[k]; *s; ) *p++ = *s++;
    for (s = ".BIN"; *s; ) *p++ = *s++;
    *p = 0;
    u8 st[0x220];
    if (CF_stat(path, st) != 0) return 1;
    u32 sz = *(u32 *)(st + 0x214);
    if (sz < 20 || sz > MAX_SIZE || (sz & 3)) return 2;
    u8 *m = (u8 *)cl_malloc(sz + 8);
    if (!m) return 3;
    u32 *pk = (u32 *)(((u32)m + 3) & ~3u);
    int fd = CF_open(path, 0, 0);
    if (fd < 0) return 4;
    u32 got = 0; int err = CF_read(fd, pk, sz, &got); CF_close(fd);
    if (err != 0 || got != sz) return 5;
    if (pk[0] != PKG_MAGIC || pk[1] + 16 != sz || pk[3] != 0) return 6;
    u32 sum = 0, n = pk[1] >> 2;
    for (u32 i = 0; i < n; i++) sum += pk[4 + i];
    if (sum != pk[2]) return 7;
    flush_caches();
    ctxs[k].magic = CL_CTX_MAGIC; ctxs[k].dir = dirs[k];
    cbslots[k] = 0;
    ((entry_t)(u32)(pk + 4))((u32)pk, &cbslots[k], &ctxs[k]);
    return 0;
}

static int cb_ok(u32 cb){
    if (!cb || (cb & 1)) return 0;
    if (!((cb >= 0x9E000000u && cb < 0xA0000000u) || (cb >= 0xDC000000u && cb < 0xE0000000u))) return 0;
    return *(volatile u32 *)(cb - 4) == CB_MAGIC;
}

int app_main(u32 pkg, u32 *cbslot, const cl_ctx *ctx){
    (void)ctx;
    lp = logbuf;
    ps("Classic Lantern D600 launcher 1.1, loaded at "); ph(pkg); nl();
    if (!read_list()) scan_folder();
    static const char *msg[] = {"loaded", "no NAME.BIN with the folder's name", "bad size", "no memory",
                                "cannot open", "read error", "not a Classic Lantern app (D6MR)", "corrupt (checksum)"};
    for (u32 k = 0; k < nfound; k++){
        ps("APPS\\"); ps(found[k]); ps("\\"); ps(found[k]); ps(".BIN: ");
        save_log();                              /* if this app freezes the camera, the log says which one */
        u32 r = run_app(k);
        ps(msg[r]);
        if (r == 0){ if (cb_ok(cbslots[k])) ps(", long-press handler registered"); napps++; }
        else cbslots[k] = 0;
        nl();
    }
    ps("apps running: "); pn(napps); nl();
    save_log();
    CL_REGISTER_LONG_PRESS(cbslot);
    return 0;
}

void app_on_long_press(u32 event){
    for (u32 i = 0; i < nfound; i++)
        if (cb_ok(cbslots[i])) ((cb_t)cbslots[i])(event);
}
