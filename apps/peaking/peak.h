/* Classic Lantern focus peaking core (internal version v26). Shared by the camera module and the PC tests.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.

   Criterion: the WIDTH of each edge transition, pixel by pixel, on the 640x480 luma.
     step  = |p[x+1]-p[x]|  (and vertically |p[y+1]-p[y]|);  range = max - min of p[x-3 .. x+4]
     A pixel is marked if step > T, the step is the largest of the 7 steps in the window and
     step >= 60 % of the range. Only even rows are analysed; each mark paints a 2x2 red block.
   T = base + 2 * median(step) of the previous round.
   Brightness-dependent threshold: in low light the Live View is much noisier in the dark areas, and a noisy
   pixel looks, pixel by pixel, exactly like a sharp edge. The noise is measured separately in 8 brightness
   zones (Y>>5) with the lower quartile of the steps (not very sensitive to texture), and each pixel uses the
   threshold of its zone, which is never lower than the global one. The strength (kb) is chosen automatically
   from the global noise. With kb = 0 the result is exactly the original single-threshold version.
   Time budget: the image is split into 8 slices. Each image analyses slices in turn until PK_BUDGET ms
   have been spent (at least one), then repaints the stored marks of all slices. With a lot of detail the
   marks refresh more slowly, but the time per image stays bounded. No function calls (runs in TftTask). */
#ifndef PEAK_H
#define PEAK_H
#define PK_W 640
#define PK_H 480
#define PK_Y 81
#define PK_CB 90
#define PK_CR 240
#define PK_NS 8                 /* slices */
#define PK_SH 60                /* rows per slice (the first starts at row 4) */
#define PK_MAXS 1500            /* marks per slice */
#define PK_HB 64
#define PK_NB 8                 /* brightness zones */
#define PK_MINB 800             /* minimum samples per zone and round to trust its noise */
#ifndef PK_BUDGET
#define PK_BUDGET 8             /* ms of analysis per image */
#endif
typedef struct {
    u32 n[PK_NS], hcount;
    u32 med, T, base, next, overflow, lastmarks, rounds, slices;
    u32 tan;                    /* ms of analysis in the last image (the rest is repaint) */
    u32 kb;                     /* brightness threshold strength x10 (0 = off) */
    u32 kauto, kbe;             /* automatic strength from the global noise; kbe = strength used this round */
    u32 Tbin[PK_NB];            /* threshold of each zone in the current round */
    u8 Tb[256];                 /* threshold per luma value */
} pk_state;
static u32 pk_list[PK_NS][PK_MAXS];
static u32 pk_hist[PK_HB];
static u32 pk_bhist[PK_NB][PK_HB];

static inline u32 pk_abs(int x){ int s=x>>31; return (u32)((x^s)-s); }
/* The width (640) is even, so row*640 + even column = index with bit 0 cleared: no division needed. */
static inline void pk_paint(volatile u8 *Y, volatile u8 *Cb, volatile u8 *Cr, u32 idx){
    u32 o=idx&~1u, q=o>>1;
    Y[o]=PK_Y; Y[o+1]=PK_Y; Y[o+PK_W]=PK_Y; Y[o+PK_W+1]=PK_Y;
    Cb[q]=PK_CB; Cb[q+PK_W/2]=PK_CB; Cr[q]=PK_CR; Cr[q+PK_W/2]=PK_CR;
}
static void pk_init(pk_state *st, u32 base){
    for(u32 i=0;i<PK_NS;i++) st->n[i]=0;
    st->hcount=0; st->med=2; st->base=base; st->T=base+2*2;
    st->next=0; st->overflow=0; st->lastmarks=0; st->rounds=0; st->slices=0; st->tan=0;
    for(u32 i=0;i<PK_HB;i++) pk_hist[i]=0;
    for(u32 b=0;b<PK_NB;b++){ st->Tbin[b]=st->T; for(u32 i=0;i<PK_HB;i++) pk_bhist[b][i]=0; }
    for(u32 i=0;i<256;i++) st->Tb[i]=(u8)st->T;
}
/* window v[-3..4] with stride s; h = |v1-v0|. Same result as checking in order, but it looks at the
   neighbouring steps first (the ones that usually reject in highly detailed areas). */
static inline int pk_win(const volatile u8 *v, int s, u32 h){
    int a0=v[-3*s], a1=v[-2*s], a2=v[-s], a3=v[0], a4=v[s], a5=v[2*s], a6=v[3*s], a7=v[4*s];
    if(pk_abs(a3-a2)>h || pk_abs(a5-a4)>h) return 0;
    if(pk_abs(a2-a1)>h || pk_abs(a6-a5)>h) return 0;
    if(pk_abs(a1-a0)>h || pk_abs(a7-a6)>h) return 0;
    int mn=a0, mx=a0;
    if(a1<mn){mn=a1;} if(a1>mx){mx=a1;} if(a2<mn){mn=a2;} if(a2>mx){mx=a2;}
    if(a3<mn){mn=a3;} if(a3>mx){mx=a3;} if(a4<mn){mn=a4;} if(a4>mx){mx=a4;}
    if(a5<mn){mn=a5;} if(a5>mx){mx=a5;} if(a6<mn){mn=a6;} if(a6>mx){mx=a6;}
    if(a7<mn){mn=a7;} if(a7>mx){mx=a7;}
    return 5*h >= 3*(u32)(mx-mn);
}
static u32 pk_slice(pk_state *st, const volatile u8 *Y, u32 sidx){
    u32 T=st->T, n=0;
    u32 y0 = 4+sidx*PK_SH, y1 = y0+PK_SH; if(y1>PK_H-4) y1=PK_H-4;
    u32 *list=pk_list[sidx], *hist=pk_hist;
    for(u32 y=y0;y<y1;y+=2){
        const volatile u8 *r0=Y+y*PK_W, *r1=r0+PK_W;
        if(!(r0[PK_W/4] | r0[PK_W/2] | r0[3*PK_W/4])) continue;           /* black band */
        st->hcount+=(PK_W-8)/4;
        for(u32 x=3;x<PK_W-5;x++){
            u32 a=r0[x], b=r0[x+1], c=r1[x];
            u32 h=pk_abs((int)b-(int)a), v=pk_abs((int)c-(int)a);
            if(!(x&3)) hist[h>PK_HB-1?PK_HB-1:h]++;
            if(h<=T && v<=T) continue;
            if(!a) continue;
            int ok=0;
            if(h>T && b) ok=pk_win(r0+x,1,h);
            if(!ok && v>T && c) ok=pk_win(r0+x,PK_W,v);
            if(!ok) continue;
            if(n<PK_MAXS) list[n++]=y*PK_W+x; else st->overflow++;
        }
    }
    st->n[sidx]=n;
    return n;
}
/* like pk_slice, but the threshold comes from the pixel's brightness zone and a histogram per zone is kept */
static u32 pk_slice_b(pk_state *st, const volatile u8 *Y, u32 sidx){
    u32 n=0; const u8 *Tb=st->Tb;
    u32 y0 = 4+sidx*PK_SH, y1 = y0+PK_SH; if(y1>PK_H-4) y1=PK_H-4;
    u32 *list=pk_list[sidx], *hist=pk_hist;
    for(u32 y=y0;y<y1;y+=2){
        const volatile u8 *r0=Y+y*PK_W, *r1=r0+PK_W;
        if(!(r0[PK_W/4] | r0[PK_W/2] | r0[3*PK_W/4])) continue;           /* black band */
        st->hcount+=(PK_W-8)/4;
        for(u32 x=3;x<PK_W-5;x++){
            u32 a=r0[x], b=r0[x+1], c=r1[x];
            u32 h=pk_abs((int)b-(int)a), v=pk_abs((int)c-(int)a);
            if(!(x&3)){ u32 hh=h>PK_HB-1?PK_HB-1:h; hist[hh]++; pk_bhist[a>>5][hh]++; }
            u32 T=Tb[a];
            if(h<=T && v<=T) continue;
            if(!a) continue;
            int ok=0;
            if(h>T && b) ok=pk_win(r0+x,1,h);
            if(!ok && v>T && c) ok=pk_win(r0+x,PK_W,v);
            if(!ok) continue;
            if(n<PK_MAXS) list[n++]=y*PK_W+x; else st->overflow++;
        }
    }
    st->n[sidx]=n;
    return n;
}
/* zone threshold = base + 2*max(global median, kb/10 * zone noise). Zone noise = fractional lower quartile
   of |step| * 2.11 (for a noise distribution this equals the median). */
static void pk_bins(pk_state *st){
    /* automatic mode: clean image (global median <= 1) -> B10; 2 -> B20; >= 3 (low light, high ISO) -> B30 */
    u32 kb = st->kauto ? (st->med<=1 ? 10u : st->med==2 ? 20u : 30u) : st->kb;
    st->kbe=kb;
    for(u32 b=0;b<PK_NB;b++){
        const u32 *c=pk_bhist[b]; u32 n=0;
        for(u32 i=0;i<PK_HB;i++) n+=c[i];
        u32 Tz=st->T;
        if(kb && n>=PK_MINB){
            u32 t4=n, acc=0, i=0;                      /* find acc*4 >= n */
            while(i<PK_HB-1 && (acc+c[i])*4<t4){ acc+=c[i]; i++; }
            u32 ci=c[i]?c[i]:1;
            int q100=(int)(i*100) + (int)(((t4-acc*4)*100)/(ci*4)) - 50;   /* quartile in hundredths */
            if(q100<0) q100=0;
            u32 e=((u32)q100*211+5000)/10000;              /* x2.11, rounded */
            u32 ek=(e*kb+5)/10;
            u32 m=st->med; if(ek>m) m=ek;
            Tz=st->base+2*m;
        }
        st->Tbin[b]=Tz;
        for(u32 i=0;i<PK_HB;i++) pk_bhist[b][i]=0;
    }
    for(u32 i=0;i<256;i++){ u32 t=st->Tbin[i>>5]; st->Tb[i]=(u8)(t>255?255:t); }
}
/* now: pointer to the millisecond clock */
static u32 pk_frame(pk_state *st, volatile u8 *Y, volatile u8 *Cb, volatile u8 *Cr, const volatile u32 *now){
    u32 t0=*now, done=0, m=0;
    do{
        u32 s=st->next;
        m+= st->kb ? pk_slice_b(st,Y,s) : pk_slice(st,Y,s);
        done++; st->slices++;
        s++;
        if(s>=PK_NS){
            s=0; st->rounds++;
            u32 half=st->hcount>>1, acc=0, med=0;
            if(st->hcount){ for(med=0;med<PK_HB-1;med++){ acc+=pk_hist[med]; if(acc>half) break; } } else med=2;
            st->med=med; st->T=st->base+2*med;
            for(u32 i=0;i<PK_HB;i++) pk_hist[i]=0;
            if(st->kb) pk_bins(st);
            st->hcount=0;
        }
        st->next=s;
    } while(done<PK_NS && (u32)(*now-t0)<PK_BUDGET);
    st->tan=*now-t0;
    for(u32 k=0;k<PK_NS;k++){ const u32 *l=pk_list[k]; u32 c=st->n[k]; for(u32 i=0;i<c;i++) pk_paint(Y,Cb,Cr,l[i]); }
    st->lastmarks=m;
    return done;
}
#endif
