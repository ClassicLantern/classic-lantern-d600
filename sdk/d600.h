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

/* What the app provides:
     int  app_main(u32 package_address, u32 *callback_slot);   first long press, in the button task
     void app_on_long_press(u32 event);                         optional; event = 1 */
int  app_main(u32 pkg, u32 *cbslot);
void app_on_long_press(u32 event);
#endif
