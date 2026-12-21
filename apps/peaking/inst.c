/* Classic Lantern D600 focus peaking - installer.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   Runs in the button task from memory obtained with movie_malloc, already relocated by inst_crt.s.
   Copies and relocates the resident part, self-tests it, hooks it and registers the long-press callback.
   Writes LOGS\\D600INST.TXT once, at the end. */
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
#include "res_img.h"
#define TFT_TABLE   ((volatile u32*)0x9E51AE84)
#define TABLE_WORDS (3*0x268/4)
#define RES_MAGIC   0x5253444D
#define WRAP_OFF    0x20
typedef void *(*malloc_t)(u32);
typedef int (*cf_create_t)(const char*, int);
typedef int (*cf_write_t)(int, const void*, u32, u32*);
typedef int (*cf_close_t)(int);
typedef int (*cf_mkdir_t)(const char*, int);
typedef u32 (*fn_t)(u32);
#define movie_malloc ((malloc_t)0x000695C0)
#define CF_create ((cf_create_t)0x0016E424)
#define CF_write  ((cf_write_t) 0x0016E30E)
#define CF_close  ((cf_close_t) 0x0016E24C)
#define CF_mkdir  ((cf_mkdir_t) 0x0016E564)
extern void flush_caches(void);

static char sbuf[1024];
static char *tp;
static void ps(const char *s){ while(*s) *tp++=*s++; }
static void ph(u32 v){ for(int i=7;i>=0;i--){ u32 x=(v>>(i*4))&15; *tp++= x<10?'0'+x:'A'+x-10; } }
static void nl(void){ *tp++='\r'; *tp++='\n'; }
static void save(void){ CF_mkdir("A:\\LOGS",0); int fd=CF_create("A:\\LOGS\\D600INST.TXT",0); if(fd<0) return; u32 w=0; CF_write(fd,sbuf,tp-sbuf,&w); CF_close(fd); }
static void step(const char *s, u32 v){ ps(s); ph(v); nl(); }
static fn_t F(u32 base,int i){ return (fn_t)(*(volatile u32*)(base+4*i)); }

typedef struct { u32 magic; const char *dir; } cl_ctx;      /* from the launcher (sdk/d600.h) */
static const char *app_dir(const cl_ctx *c){
    u32 a=(u32)c;
    if(a<0x9E000000u || a>=0xA0000000u || (a&3)) return 0;
    return c->magic==0x434C4150u ? c->dir : 0;
}
static const char *g_dir;
static int inst_body(u32 pkg, u32 *cbslot);
int inst_main(u32 pkg, u32 *cbslot, const cl_ctx *ctx)
{
    tp=sbuf;
    g_dir=app_dir(ctx);
    int r=inst_body(pkg, cbslot);
    save();
    return r;
}
static int inst_body(u32 pkg, u32 *cbslot)
{
    ps("Classic Lantern D600 focus peaking 1.1 installer"); nl();
    step("loaded at ",pkg);
    {
        u32 v=((volatile u32*)0x9E51AB20)[0x65];
        if(v!=0x001AB50Au){
            if(v<0x40000u || v>=0xB40000u){
                u32 base=v-WRAP_OFF;
                if(*(volatile u32*)base!=RES_MAGIC){ step("unexpected pointer in the interrupt table ",v); return 0; }
                step("already installed (not repeated), base ",base);
            } else step("interrupt entry 0x65 is not the expected one, not installing: ",v);
            return 0;
        }
    }
    u8 *p=(u8*)movie_malloc(RES_TOTAL+16);
    step("P1 malloc ",(u32)p);
    if(!p) return 0;
    u32 base=((u32)p+3)&~3u; u8 *d=(u8*)base;
    for(u32 i=0;i<RES_IMG_LEN;i++) d[i]=res_img[i];
    for(u32 i=RES_IMG_LEN;i<RES_TOTAL;i++) d[i]=0;
    for(u32 k=0;k<RES_NREL;k++){ volatile u16 *h=(volatile u16*)(base+res_rel[k]); u32 v=((u32)h[0]<<16)|h[1]; v+=base; h[0]=v>>16; h[1]=v&0xFFFF; }
    if(*(volatile u32*)base!=RES_MAGIC){ step("P2 copy FAILED ",*(volatile u32*)base); return 0; }
    step("P2 copied and relocated at ",base);
    flush_caches();
    step("P3 caches flushed ",0);
    u32 r=F(base,2)(base);
    step("P4 ping (must be base^5A5A5A5A) ",r);
    if(r!=(base^0x5A5A5A5Au)) return 0;
    if(g_dir){                                   /* settings file in the app's own folder */
        char *d=(char*)((volatile u32*)base)[7]; const char *q=g_dir; u32 n=0;
        while(*q && n<34){ d[n++]=*q++; }
        q="\\PEAKING.TXT"; while(*q) d[n++]=*q++; d[n]=0;
        ps("settings file "); ps(d); nl();
    }
    r=F(base,3)(base);
    step("P5 prepared, original entry 0x65 (must be 001AB50A) ",r);
    r=F(base,4)(base);
    step("P6 wrapper self-test (1 = good) ",r);
    if(r!=1) return 0;
    r=F(base,5)(base);
    step("P7 interrupt hooked (1 = yes) ",r);
    if(cbslot){ *cbslot=((volatile u32*)base)[6]; step("P8 long-press callback at ",*cbslot); }
    step("P9 installation finished ",0);
    return 0;
}
