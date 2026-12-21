/* Classic Lantern loader v1 for the Nikon D600 (firmware C 1.04) - logic part.
   Runs in the button task (task 0x33) every time it stores the button map.
   State: 4 words at the top of that task's stack that the firmware writes when the task starts and
   never reads again (R8-R11 saved by the task's main function, which never returns). They are found
   through R14, the frame pointer of that function.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
typedef unsigned int u32; typedef unsigned char u8;
#define CLOCK      (*(volatile u32*)0x68003940u)   /* milliseconds */
#define LUPA       0x04000000u                     /* zoom-out (magnifier) / ISO button */
#define ST_MAGIC   0x4C555041u                     /* "LUPA" */
#define CB_MAGIC   0x44364342u                     /* "D6CB": word right before the callback */
#define PKG_MAGIC  0x44364D52u                     /* "D6MR": relocatable module */
#define F_DOWN     1u
#define F_CANCEL   2u
#define F_LOADED   4u
#define F_TRIES    0xF00u
#define HOLD_MIN   2000u
#define HOLD_MAX   60000u
#define MAXSZ      0x40000u

typedef int  (*cf_stat_t)(const char*, void*);
typedef int  (*cf_open_t)(const char*, int, int);
typedef int  (*cf_read_t)(int, void*, u32, u32*);
typedef int  (*cf_close_t)(int);
typedef void*(*malloc_t)(u32);
typedef u32  (*entry_t)(u32 base, u32 *cbslot);
typedef void (*cb_t)(u32 ev);
#define CF_stat  ((cf_stat_t) 0x0016E4C0)
#define CF_open  ((cf_open_t) 0x0016E214)
#define CF_read  ((cf_read_t) 0x0016E2B0)
#define CF_close ((cf_close_t)0x0016E24C)
#define movie_malloc ((malloc_t)0x000695C0)
extern void flush_caches(void);

struct st { u32 magic, t0, flags, cb; };

static int in_ram(u32 a){ return (a>=0x9E000000u && a<0xA0000000u) || (a>=0xDC000000u && a<0xE0000000u); }

static u32 load(u32 *cbslot, struct st *s)
{
    u8 sb[0x220];
    static const char name[] = "A:\\D600MOD\\D600APP.BIN";
    if (CF_stat(name, sb) != 0) return 0;
    u32 sz = *(u32*)(sb + 0x214);
    if (sz < 20 || sz > MAXSZ || (sz & 3)) return 0;
    if ((s->flags & F_TRIES) >= 0x300u) return 0;      /* at most 3 attempts that allocate memory */
    u8 *m = (u8*)movie_malloc(sz + 8);
    if (!m) return 0;
    s->flags += 0x100u;
    u32 *p = (u32*)(((u32)m + 3) & ~3u);
    int fd = CF_open(name, 0, 0);
    if (fd < 0) return 0;
    u32 got = 0;
    int err = CF_read(fd, p, sz, &got);
    CF_close(fd);
    if (err != 0 || got != sz) return 0;
    if (p[0] != PKG_MAGIC || p[1] + 16 != sz || (p[1] & 3) || p[3] != 0) return 0;
    u32 sum = 0, n = p[1] >> 2;
    for (u32 i = 0; i < n; i++) sum += p[4 + i];
    if (sum != p[2]) return 0;
    flush_caches();
    ((entry_t)(u32)(p + 4))((u32)p, cbslot);
    return 1;
}

void key_hook_c(u32 key, u32 fp)
{
    if (fp < 0x9F1D5000u || fp >= 0x9F1D8000u || (fp & 3)) return;
    struct st *s = (struct st*)(fp + 8);
    if (s->magic != ST_MAGIC) { s->t0 = 0; s->flags = 0; s->cb = 0; s->magic = ST_MAGIC; }
    u32 f = s->flags;
    if (!(f & F_DOWN)) {
        if (key == LUPA) { s->t0 = CLOCK; s->flags = (f | F_DOWN) & ~F_CANCEL; }
        return;
    }
    if (key == LUPA) return;                                   /* still held, alone */
    if (key & LUPA) { s->flags = f | F_CANCEL; return; }       /* another button was pressed too */
    s->flags = f & ~(F_DOWN | F_CANCEL);                       /* released */
    if (f & F_CANCEL) return;
    u32 dt = CLOCK - s->t0;
    if (dt < HOLD_MIN || dt > HOLD_MAX) return;
    u32 cb = s->cb;
    if (cb) {
        if ((cb & 1) == 0 && in_ram(cb) && *(volatile u32*)(cb - 4) == CB_MAGIC) { ((cb_t)cb)(1); return; }
        s->cb = 0;
    }
    if (s->flags & F_LOADED) return;
    if (load(&s->cb, s)) s->flags |= F_LOADED;
}
