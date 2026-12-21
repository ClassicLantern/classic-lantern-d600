/* Classic Lantern focus peaking for the Nikon D600, firmware C 1.04 (internal version v26).
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   Resident part. It wraps the TftTask handler Update_Layer1 (0x1C7A8C): right before each Live View image
   is queued for the screen, it analyses slices of the image for up to 8 ms and paints in red the edges whose
   transition is 1-2 pixels wide (see peak.h). The threshold depends on the image noise per brightness zone.
   A second long press of the zoom-out button writes LOGS\\D600PK.TXT and saves the Live View image
   without marks as LOGS\\CAPnn.BIN (640x480, 8-bit luma).
   Safety: if 30 images in a row take more than 60 ms (should not happen with the time budget), peaking
   switches itself off until the camera is turned off. */
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
#define IRQ_TABLE ((volatile u32*)0x9E51AB20)
#define IRQ_TFT   0x65
#define IRQ_TFT_ORIG 0x001AB50A
#define TFT_TABLE ((volatile u32*)0x9E51AE84)
#define TFT_WORDS (3*0x268/4)
#define UPD_ORIG  0x001C7A8Cu
#define HW        ((volatile u32*)0x40040000)
#define CLOCK_MS  (*(volatile u32*)0x68003940)
typedef int (*cf_create_t)(const char*, int);
typedef int (*cf_write_t)(int, const void*, u32, u32*);
typedef int (*cf_close_t)(int);
typedef int (*cf_mkdir_t)(const char*, int);
#define CF_create ((cf_create_t)0x0016E424)
#define CF_write  ((cf_write_t) 0x0016E30E)
#define CF_close  ((cf_close_t) 0x0016E24C)
#define CF_mkdir  ((cf_mkdir_t) 0x0016E564)
static char txtbuf[2048];   /* own buffer (the log is written from the button task) */
#define TXTBUF    txtbuf
extern int itron_get_tim(void *pk);
extern int call_fn(void *fn);
extern void irq_wrap(void);
extern void upd_wrap(void);

void *memset(void *d, int c, unsigned n){ u8 *p=d; while(n--) *p++=(u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned n){ u8 *p=d; const u8 *q=s; while(n--) *p++=*q++; return d; }
#include "peak.h"
static pk_state g_pk;

#define SENS_DEF 0
static const u32 sens_base[4]={12,9,6,4};     /* level 0 = fewest marks ... 3 = most marks */
u32 g_base;                                     /* threshold base in use */
#define KB_DEF 10
char g_cfgpath[48]="A:\\D600MOD\\PEAKING.TXT";   /* replaced by the installer when loaded by the launcher */
u32 g_kb=KB_DEF, g_kauto=1;           /* brightness threshold strength x10 (B in PEAKING.TXT; 0 = off); no B = automatic */
typedef void *(*malloc_t)(u32);
#define movie_malloc ((malloc_t)0x000695C0)
extern int itron_dly_tsk(u32 ms);
volatile u32 g_capreq, g_capdone, g_caprow, g_caprows; u32 *g_capbuf; u32 g_ncap, g_capsz;
typedef int (*cf_open_t)(const char*, int, int);
typedef int (*cf_read_t)(int, void*, u32, u32*);
#define CF_open ((cf_open_t)0x0016E214)
#define CF_read ((cf_read_t)0x0016E2B0)
u32 g_sens=SENS_DEF, g_cfg, g_slow, g_l1done;   /* g_cfg: 0 = no file, 1 = read from the file, 2 = file without a valid value */
static inline u32 nwin(u32 a){ return (a&0x1FFFFFFFu)|0x80000000u; }
static inline int okbuf(u32 a){ a&=0x1FFFFFFFu; return a>=0x1E000000u && a<0x1F000000u && !(a&3); }

u32 g_orig52, g_irqcnt, g_ncalls, g_nupd, g_nslots, g_slots[8];
u32 g_nframes, g_tsum, g_tmax, g_marksum, g_nfmt, g_off, g_offat, g_ansum, g_anmax, g_rpmax;
struct info { u32 magic, tim_install, tim_dump, dumps, base, hooked; } I;

void snap_irq(void){ g_irqcnt++; }

/* from upd_wrap, in TftTask context, before the image is queued */
void on_update(u32 *payload){
    g_nupd++;
    if(!(HW[0x300/4]&0x40000000u)) return;        /* only in Live View (layer 2 active) */
    if(!payload || ((u32)payload&3)) return;
    u32 d=payload[0];
    if(!d || (d&3) || (d&0xF0000000u)!=0x90000000u) return;
    const volatile u32 *D=(const volatile u32*)d;
    if(D[2]!=PK_W || D[3]!=PK_H){ g_nfmt++; return; }
    u32 y=D[0x28/4], cb=D[0x2C/4], cr=D[0x30/4];
    if(!okbuf(y)||!okbuf(cb)||!okbuf(cr)) return;
    if(g_capreq && g_capbuf){                     /* capture requested: copy the luma before anything is painted */
        const volatile u32 *src=(const volatile u32*)(nwin(y)+g_caprow*PK_W);
        for(u32 i=0;i<g_caprows*PK_W/4;i++) g_capbuf[i]=src[i];
        g_capreq=0; g_capdone=1;
    }
    if(g_off) return;
    u32 t0=CLOCK_MS;
    u32 m=pk_frame(&g_pk,(volatile u8*)nwin(y),(volatile u8*)nwin(cb),(volatile u8*)nwin(cr),(const volatile u32*)0x68003940);
    u32 dt=CLOCK_MS-t0;
    g_nframes++; g_tsum+=dt; if(dt>g_tmax) g_tmax=dt; g_marksum+=m;
    g_ansum+=g_pk.tan; if(g_pk.tan>g_anmax) g_anmax=g_pk.tan; if(dt-g_pk.tan>g_rpmax) g_rpmax=dt-g_pk.tan;
    if(dt>60) g_slow++; else g_slow=0;
    if(g_slow>=30){ g_off=1; g_offat=g_nframes; }
}

static u32 now_tim(void){ u32 b[2]={0,0}; itron_get_tim(b); return b[1]; }
u32 res_ping(u32 base){ return base ^ 0x5A5A5A5A; }
u32 res_prepare(u32 base){
    g_irqcnt=g_ncalls=g_nupd=g_nslots=g_nframes=g_tsum=g_tmax=g_marksum=g_nfmt=g_slow=g_off=g_offat=g_l1done=g_ansum=g_anmax=g_rpmax=0;
    memset(&I,0,sizeof I); I.base=base; I.tim_install=now_tim(); I.magic=0x5045414B;
    g_orig52=IRQ_TABLE[IRQ_TFT];
    g_sens=SENS_DEF; g_cfg=0; g_base=sens_base[SENS_DEF]; g_kb=KB_DEF; g_kauto=1; g_capreq=g_capdone=0;
    {   /* optional settings file (APPS\\PEAKING\\PEAKING.TXT or D600MOD\\PEAKING.TXT): 0-3 = level (0 fewest marks, 3 most); 10-40 = threshold base */
        char b[64]; u32 got=0;
        int fd=CF_open(g_cfgpath,0,0);
        if(fd>=0){
            if(CF_read(fd,b,sizeof b,&got)<0) got=0;
            CF_close(fd);
            g_cfg=2;
            if(got>sizeof b) got=sizeof b;
            int lvl_done=0;
            for(u32 i=0;i<got;){
                char ch=b[i];
                if(ch=='B'||ch=='b'){                         /* B followed by 0-30: brightness threshold strength */
                    u32 k=i+1, v=0, nd=0;
                    while(k<got && b[k]>='0' && b[k]<='9' && nd<3){ v=v*10+(u32)(b[k]-'0'); k++; nd++; }
                    if(nd && nd<3 && v<=30){ g_kb=v; g_kauto=0; if(g_cfg==2) g_cfg=1; }
                    i=k; continue;
                }
                if(ch>='0' && ch<='9'){                       /* first number: level 0-3 or base 10-40 */
                    u32 k=i, v=0, nd=0;
                    while(k<got && b[k]>='0' && b[k]<='9' && nd<4){ v=v*10+(u32)(b[k]-'0'); k++; nd++; }
                    if(!lvl_done && nd<4){
                        if(v<=3){ g_sens=v; g_base=sens_base[v]; g_cfg=1; }
                        else if(v>=10 && v<=40){ g_sens=v; g_base=v; g_cfg=1; }
                    }
                    lvl_done=1; i=k; continue;
                }
                i++;
            }
        }
    }
    pk_init(&g_pk, g_base); g_pk.kb=g_kauto?10:g_kb; g_pk.kauto=g_kauto; g_pk.kbe=g_pk.kb;
    for(u32 i=0;i<TFT_WORDS && g_nslots<8;i++) if(TFT_TABLE[i]==UPD_ORIG) g_slots[g_nslots++]=i;
    return g_orig52;
}
static int dummy(void){ return 0x77; }
u32 res_selftest(u32 base){
    if(g_orig52!=IRQ_TFT_ORIG) return 0xE1;
    if(g_nslots==0) return 0xE3;
    g_orig52=(u32)dummy;
    int r=call_fn((void*)irq_wrap);
    u32 ok = r==0x77 && g_irqcnt==1;
    g_orig52=IRQ_TFT_ORIG; g_irqcnt=0;
    u32 z=0; on_update(&z); ok = ok && g_nupd==1 && g_nframes==0; g_nupd=0;
    return ok?1:0xE2;
}
u32 res_hook(u32 base){
    if(IRQ_TABLE[IRQ_TFT]!=IRQ_TFT_ORIG || g_orig52!=IRQ_TFT_ORIG) return 0;
    u32 n=0;
    for(u32 k=0;k<g_nslots;k++){ u32 i=g_slots[k]; if(TFT_TABLE[i]==UPD_ORIG){ TFT_TABLE[i]=(u32)upd_wrap; n++; } }
    IRQ_TABLE[IRQ_TFT]=(u32)irq_wrap; I.hooked=1;
    return 1+(n<<8);
}

static char *tp;
static void ps(const char *s){ while(*s) *tp++=*s++; }
static void pd(u32 v){ char b[12]; int n=0; do{ b[n++]='0'+v%10; v/=10; }while(v); while(n) *tp++=b[--n]; }
static void nl(void){ *tp++='\r'; *tp++='\n'; }
static u32 write_file(const char *name, const void *data, u32 len){
    int fd=CF_create(name,0); if(fd<0) return 0;
    u32 tot=0; const u8 *p=data;
    while(len){ u32 c=len>0x10000u?0x10000u:len, w=0; if(CF_write(fd,p,c,&w)<0 || w!=c){ tot+=w; break; } p+=c; len-=c; tot+=c; }
    CF_close(fd); return tot;
}
/* callback for the long press of the zoom-out button once loaded: log + Live View capture */
u32 res_log(u32 ev){
    (void)ev;
    g_ncalls++; I.tim_dump=now_tim(); I.dumps=g_ncalls;
    CF_mkdir("A:\\LOGS",0);
    tp=TXTBUF;
    ps("Classic Lantern D600 focus peaking 1.2, log #"); pd(g_ncalls); nl();
    ps("PEAKING.TXT level/base "); pd(g_sens); ps(", threshold base "); pd(g_base);
    ps(" ["); ps(g_cfgpath); ps("]");
    ps(g_cfg==1?" (from PEAKING.TXT)":g_cfg==2?" (PEAKING.TXT not valid: default)":" (no PEAKING.TXT: default)"); nl();
    if(g_kauto){ ps("brightness threshold: automatic, now B"); pd(g_pk.kbe); }
    else { ps("brightness threshold: B"); pd(g_kb); ps(g_kb?" (fixed)":" (off)"); }
    nl();
    ps("threshold per brightness zone (dark to bright):"); for(u32 z=0;z<PK_NB;z++){ ps(" "); pd(g_pk.Tbin[z]); } nl();
    ps("TftTask entries wrapped: "); pd(g_nslots); nl();
    ps("Live View frames: "); pd(g_irqcnt); ps(", images received: "); pd(g_nupd); nl();
    ps("images with peaking: "); pd(g_nframes); ps(", with unexpected format: "); pd(g_nfmt); nl();
    if(g_nframes){
        ps("time per image: average "); pd(g_tsum/g_nframes); ps(" ms, max "); pd(g_tmax); ps(" ms"); nl();
        ps("  of which analysis: average "); pd(g_ansum/g_nframes); ps(" ms, max "); pd(g_anmax); ps(" ms"); nl();
        ps("  of which repaint: average "); pd((g_tsum-g_ansum)/g_nframes); ps(" ms, max "); pd(g_rpmax); ps(" ms"); nl();
        ps("slices analysed per image (average x10): "); pd(g_marksum*10/g_nframes); ps(", full rounds: "); pd(g_pk.rounds); ps(", overflows: "); pd(g_pk.overflow); nl();
        ps("noise (median) "); pd(g_pk.med); ps(", current threshold "); pd(g_pk.T); nl();
    }
    if(g_off){ ps("PEAKING SWITCHED OFF (too slow) at image "); pd(g_offat); nl(); }
    /* Live View capture (luma only, no marks), in chunks of rows so that little memory is needed */
    if(!g_capbuf){
        static const u32 sz[3]={64000u,32000u,12800u};
        for(u32 k=0;k<3 && !g_capbuf;k++){ u8 *m=(u8*)movie_malloc(sz[k]+8); if(m){ g_capbuf=(u32*)(((u32)m+3)&~3u); g_capsz=sz[k]; } }
    }
    if(!g_capbuf){ ps("capture: no memory"); nl(); }
    else if(g_ncap>=20){ ps("capture: already 20 since power-on"); nl(); }
    else {
        static char cn[]="A:\\LOGS\\CAP00.BIN";
        u32 nr=g_capsz/PK_W, tot=0, ok=1;
        cn[11]=(char)('0'+(g_ncap+1)/10); cn[12]=(char)('0'+(g_ncap+1)%10);
        int fd=-1;
        for(u32 r=0;ok && r<PK_H;r+=nr){
            u32 rows=PK_H-r<nr?PK_H-r:nr;
            g_capdone=0; g_caprow=r; g_caprows=rows; g_capreq=1;
            for(u32 w=0;w<50 && !g_capdone;w++) itron_dly_tsk(20);
            g_capreq=0;
            if(!g_capdone){ ps("capture: no Live View image (press LV first)"); nl(); ok=0; break; }
            if(fd<0){ fd=CF_create(cn,0); if(fd<0){ ps("capture: could not create the file"); nl(); ok=0; break; } }   /* only once there is an image */
            u32 wr=0; if(CF_write(fd,g_capbuf,rows*PK_W,&wr)<0 || wr!=rows*PK_W){ ps("capture: write error"); nl(); ok=0; break; }
            tot+=wr;
        }
        if(fd>=0) CF_close(fd);
        if(ok){ g_ncap++; ps("capture saved: "); ps(cn+3); ps(", "); pd(tot); ps(" bytes in chunks of "); pd(nr); ps(" rows"); nl(); }
    }
    write_file("A:\\LOGS\\D600PK.TXT",TXTBUF,tp-TXTBUF);
    return 1;
}
