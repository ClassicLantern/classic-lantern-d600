/* Classic Lantern D600 app SDK: firmware functions and helpers (Nikon D600, firmware C 1.04).
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   Addresses are only valid for firmware C 1.04. See docs/APPS.md. */
#ifndef CL_D600_H
#define CL_D600_H
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;

/* Card file functions. Paths use a drive letter: "A:\\FOLDER\\FILE.EXT" (A: = slot 1). 8.3 names. */
typedef int  (*cl_stat_t)(const char *path, void *buf544);   /* 0 if it exists; size at buf+0x214 */
typedef int  (*cl_open_t)(const char *path, int mode, int flags);   /* mode 0 = read; fd >= 0 */
typedef int  (*cl_create_t)(const char *path, int flags);     /* create/truncate for writing; fd >= 0 */
typedef int  (*cl_read_t)(int fd, void *buf, u32 len, u32 *done);   /* 0 = ok */
typedef int  (*cl_write_t)(int fd, const void *buf, u32 len, u32 *done);
typedef int  (*cl_close_t)(int fd);
typedef int  (*cl_mkdir_t)(const char *path, int flags);
#define CF_stat   ((cl_stat_t)  0x0016E4C0)
#define CF_open   ((cl_open_t)  0x0016E214)
#define CF_create ((cl_create_t)0x0016E424)
#define CF_read   ((cl_read_t)  0x0016E2B0)
#define CF_write  ((cl_write_t) 0x0016E30E)
#define CF_close  ((cl_close_t) 0x0016E24C)
#define CF_mkdir  ((cl_mkdir_t) 0x0016E564)

/* Memory from the firmware's pool 1 (never fails silently: returns 0 if there is not enough). */
typedef void *(*cl_malloc_t)(u32 size);
#define cl_malloc ((cl_malloc_t)0x000695C0)

/* Millisecond clock. */
#define CL_CLOCK_MS (*(volatile u32 *)0x68003940)

/* Button map written by the button task; bit 0x04000000 = zoom-out / ISO. */
#define CL_BUTTONS (*(volatile u32 *)0x9E3D280C)
#define CL_BTN_ZOOM_OUT 0x04000000u

/* From sdk/app_crt.s */
extern int  cl_dly_tsk(u32 ms);           /* sleep the current task for ms milliseconds */
extern void flush_caches(void);           /* after writing code to memory */
extern void cl_callback(void);            /* trampoline to app_on_long_press(), signed for the loader */

/* Register app_on_long_press() so later long presses of the zoom-out button call it. */
#define CL_REGISTER_LONG_PRESS(cbslot) do { if (cbslot) *(cbslot) = (u32)cl_callback; } while (0)

/* Card functions to list a folder. path like "A:\\APPS" (no trailing backslash).
   cl_readdir returns >= 0 for an entry, CL_DIR_END at the end, < 0 on error.
   The entry buffer has the same layout as the CF_stat buffer (0x220 bytes):
   +0 name as "NAME.EXT" (C string), +0x20E attributes (0x10 = folder), +0x214 size. */
typedef int (*cl_opendir_t)(const char *path, u32 *dir);
typedef int (*cl_readdir_t)(u32 dir, void *entry544);
typedef int (*cl_closedir_t)(u32 dir);
#define CF_opendir  ((cl_opendir_t) 0x0016E5DC)
#define CF_readdir  ((cl_readdir_t) 0x0016E648)
#define CF_closedir ((cl_closedir_t)0x0016E67C)
#define CL_DIR_END  ((int)0x80000030)
#define CL_ATTR_DIR 0x10

/* Context the launcher passes to each app (third argument of app_main). */
#define CL_CTX_MAGIC 0x434C4150u           /* "CLAP" */
typedef struct { u32 magic; const char *dir; } cl_ctx;   /* dir: the app's folder, e.g. "A:\\APPS\\PEAKING" */
/* The app's folder, or 0 when the app was loaded without the launcher (then R6 is not a context). */
static inline const char *cl_app_dir(const cl_ctx *c){
    u32 a = (u32)c;
    if (a < 0x9E000000u || a >= 0xA0000000u || (a & 3)) return 0;
    return c->magic == CL_CTX_MAGIC ? c->dir : 0;
}

/* What the app provides:
     int  app_main(u32 package_address, u32 *callback_slot, const cl_ctx *ctx);   first long press
     void app_on_long_press(u32 event);                         optional; event = 1 */
int  app_main(u32 pkg, u32 *cbslot, const cl_ctx *ctx);
void app_on_long_press(u32 event);
#endif
