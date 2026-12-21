/* Native (PC) bench of the peaking core: native_bench in.y outY outCb outCr n_images base [kb] [auto]. GPL-3.0-or-later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
#include "../modules/peaking/peak.h"
static pk_state st;
static volatile u32 clk;
int main(int argc,char**argv){
    static u8 Y0[640*480], Y[640*480], Cb[320*480], Cr[320*480];
    FILE*f=fopen(argv[1],"rb"); if(fread(Y0,1,sizeof Y0,f)!=sizeof Y0) return 1; fclose(f);
    int nimg=atoi(argv[5]); u32 base=atoi(argv[6]); u32 kb=argc>7?atoi(argv[7]):0;
    pk_init(&st,base); st.kb=kb; st.kauto=argc>8?atoi(argv[8]):0; if(st.kauto) st.kb=10; u32 done=0;
    for(int k=0;k<nimg;k++){ memcpy(Y,Y0,sizeof Y); memset(Cb,128,sizeof Cb); memset(Cr,128,sizeof Cr); done=pk_frame(&st,Y,Cb,Cr,&clk); }
    f=fopen(argv[2],"wb"); fwrite(Y,1,sizeof Y,f); fclose(f);
    f=fopen(argv[3],"wb"); fwrite(Cb,1,sizeof Cb,f); fclose(f);
    f=fopen(argv[4],"wb"); fwrite(Cr,1,sizeof Cr,f); fclose(f);
    u32 tot=0; for(int i=0;i<PK_NS;i++) tot+=st.n[i];
    printf("slices in the last image %u, median %u T %u marks %u overflow %u\n",done,st.med,st.T,tot,st.overflow);
    if(kb){ printf("kbe %u Tbin",st.kbe); for(int b=0;b<PK_NB;b++) printf(" %u",st.Tbin[b]); printf("\n"); }
    return 0;
}
