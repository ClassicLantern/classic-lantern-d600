import com.nikonhacker.emu.*;
import com.nikonhacker.emu.memory.*;
import com.nikonhacker.emu.peripherials.interruptController.fr.FrInterruptController;
import com.nikonhacker.disassembly.fr.FrCPUState;
import java.nio.file.*;
import java.util.*;
/* Classic Lantern D600: loader + peaking module test on the NikonHacker FR emulator.
   Simulates CF_*, movie_malloc and the OS calls. Usage: java -Droot=<d600 dir> LoaderTest frame.y ref_prefix noisy.y noisy_ref_prefix */
public class LoaderTest {
    static final int STUB=0x00531C00, STOP=0x00200000, KEYW=0x9E3D280C, CLK=0x68003940;
    static final int CF_STAT=0x0016E4C0, CF_OPEN=0x0016E214, CF_READ=0x0016E2B0, CF_CLOSE=0x0016E24C, CF_CREATE=0x0016E424, CF_WRITE=0x0016E30E, CF_MKDIR=0x0016E564, MALLOC=0x000695C0, UPD_ORIG=0x001C7A8C;
    static final int FP=0x9F1D77E4, SP0=0x9F1D7740;
    static final String ROOT=System.getProperty("root","..");
    static DebuggableMemory mem; static FrCPUState cpu; static FrEmulator emu;
    static Map<String,byte[]> files=new HashMap<>(); static Map<String,StringBuilder> written=new TreeMap<>();
    static int heap=0x9E700000, mallocShift=0; static List<String> calls=new ArrayList<>(); static int openFd=-1; static String openName; static int failures=0;
    static boolean frameOnDelay=false; static int updFn=0, ndly=0, PAY=0x9E100000; static byte[] frameY;
    static void nestedFrame() throws Exception {
        int[] r=new int[16]; for(int i=0;i<16;i++) r[i]=cpu.getReg(i); int rp=cpu.getReg(FrCPUState.RP), mdh=cpu.getReg(FrCPUState.MDH), mdl=cpu.getReg(FrCPUState.MDL), pc=cpu.pc;
        if(frameY!=null) for(int i=0;i<frameY.length;i++) mem.store8(0x9E015E00+i,frameY[i]&0xFF);
        cpu.setReg(4,PAY); cpu.setReg(15,0x9F100000); run(updFn);
        for(int i=0;i<16;i++) cpu.setReg(i,r[i]); cpu.setReg(FrCPUState.RP,rp); cpu.setReg(FrCPUState.MDH,mdh); cpu.setReg(FrCPUState.MDL,mdl); cpu.pc=pc;
    }
    static String cstr(int a){ StringBuilder s=new StringBuilder(); for(int c;(c=mem.loadUnsigned8(a++))!=0;) s.append((char)c); return s.toString(); }
    static void ret(int v){ cpu.setReg(4,v); cpu.pc=cpu.getReg(FrCPUState.RP); }
    static boolean intercept(){
        int pc=cpu.pc;
        if(pc==CF_STAT){ String n=cstr(cpu.getReg(4)); calls.add("stat "+n); byte[] f=files.get(n); if(f==null){ret(-1);return true;} mem.store32(cpu.getReg(5)+0x214,f.length); ret(0); return true; }
        if(pc==CF_OPEN){ String n=cstr(cpu.getReg(4)); calls.add("open "+n); if(!files.containsKey(n)){ret(-2);return true;} openName=n; ret(7); return true; }
        if(pc==CF_READ){ byte[] f=files.get(openName); int b=cpu.getReg(5), n=Math.min(cpu.getReg(6),f.length); for(int i=0;i<n;i++) mem.store8(b+i,f[i]&0xFF); mem.store32(cpu.getReg(7),n); calls.add("read "+n); ret(0); return true; }
        if(pc==CF_CLOSE){ calls.add("close"); ret(0); return true; }
        if(pc==CF_MKDIR){ calls.add("mkdir "+cstr(cpu.getReg(4))); ret(0); return true; }
        if(pc==CF_CREATE){ openName=cstr(cpu.getReg(4)); calls.add("create "+openName); written.put(openName,new StringBuilder()); ret(9); return true; }
        if(pc==CF_WRITE){ int b=cpu.getReg(5), n=cpu.getReg(6); StringBuilder s=written.get(openName); for(int i=0;i<n;i++) s.append((char)mem.loadUnsigned8(b+i)); mem.store32(cpu.getReg(7),n); ret(0); return true; }
        if(pc==MALLOC){ int n=cpu.getReg(4); int p=heap+mallocShift; heap=(heap+n+64+15)&~15; calls.add("malloc "+n+" -> "+Integer.toHexString(p)); ret(p); return true; }
        if(pc==UPD_ORIG){ ret(0x55); return true; }
        if(mem.loadUnsigned16(pc)==0x1F40){ // INT #0x40
            int code=cpu.getReg(12);
            if(code==0xFFFFFFAC){ int b=cpu.getReg(4); mem.store16(b+2,0); mem.store32(b+4,mem.load32(CLK)); }
            else if(code==0xFFFFFFAB){ ndly++; if(frameOnDelay && updFn!=0){ try{ nestedFrame(); }catch(Exception ex){ throw new RuntimeException(ex);} } }
            else calls.add("INT code "+Integer.toHexString(code));
            cpu.setReg(12,0); cpu.pc=pc+2; return true;
        }
        return false;
    }
    static long run(int fn) throws Exception {
        cpu.setReg(FrCPUState.RP,STOP); cpu.pc=fn; long n=0;
        while(cpu.pc!=STOP){ if(!intercept()) emu.onClockTick(); if(++n>80_000_000L) throw new RuntimeException("does not return, pc="+Integer.toHexString(cpu.pc)); }
        return n;
    }
    static int[] saveRegs(){ int[] r=new int[16]; for(int i=0;i<16;i++) r[i]=cpu.getReg(i); return r; }
    /* llama al gancho como lo haria la tarea de botones: R4 = mapa de botones, R14 = marco de su funcion principal */
    static void key(int k,int t,int fp) throws Exception {
        mem.store32(CLK,t);
        for(int i=0;i<16;i++) cpu.setReg(i,0x50500000+i*0x111);
        cpu.setReg(4,k); cpu.setReg(14,fp); cpu.setReg(15,SP0);
        cpu.setReg(FrCPUState.MDH,0x0D0D0D0D); cpu.setReg(FrCPUState.MDL,0x0E0E0E0E);
        int[] before=saveRegs();
        run(STUB);
        for(int i=0;i<16;i++) if(i!=12 && cpu.getReg(i)!=before[i]) fail("register R"+i+" changed after key("+Integer.toHexString(k)+")");
        if(cpu.getReg(FrCPUState.MDH)!=0x0D0D0D0D || cpu.getReg(FrCPUState.MDL)!=0x0E0E0E0E) fail("MDH/MDL changed");
        if(mem.load32(KEYW)!=k) fail("button map not stored");
    }
    static void fail(String s){ failures++; System.out.println("  FAIL: "+s); }
    static void check(boolean c,String s){ if(!c) fail(s); else System.out.println("  ok: "+s); }
    static void freshStack(){ for(int i=4;i<=0x18;i+=4) mem.store32(FP+i,0xA5A50000+i); }
    static int st(int i){ return mem.load32(FP+8+4*i); }
    public static void main(String[] a) throws Exception {
        mem=new DebuggableMemory(false); mem.setLogMemoryMessages(false);
        byte[] stub=Files.readAllBytes(Paths.get(ROOT+"/loader/build/keyhook.bin"));
        for(int i=0;i<stub.length;i++) mem.store8(STUB+i,stub[i]&0xFF);
        cpu=new FrCPUState(STUB); Platform pf=new Platform(new MasterClock()); pf.setCpuState(cpu); pf.setMemory(mem);
        emu=new FrEmulator(pf); emu.setContext(mem,cpu,new FrInterruptController(pf));
        mem.store32(0x9E51AB20+0x65*4,0x001AB50A);
        for(int i=0;i<3*0x268;i+=4) mem.store32(0x9E51AE84+i,0x001C7000);
        int[] sl={0x124,0x1D4,0x22C}; for(int s: sl) mem.store32(0x9E51AE84+s,UPD_ORIG);
        byte[] mod=Files.readAllBytes(Paths.get(ROOT+"/modules/peaking/out/D600APP.BIN"));
        String APP="A:\\D600MOD\\D600APP.BIN";

        System.out.println("1) no file: hold 3 s and release");
        freshStack(); key(LUPA(),1000,FP); key(0,4000,FP);
        check(calls.size()==1 && calls.get(0).startsWith("stat"),"only looks for the file ("+calls+")");
        calls.clear(); files.put(APP,mod); files.put("A:\\D600MOD\\PEAKING.TXT",System.getProperty("pk","2").getBytes());

        System.out.println("2) short press (1.2 s)");
        key(LUPA(),10000,FP); key(0,11200,FP); check(calls.isEmpty(),"nothing loaded");
        System.out.println("3) 3 s but another button pressed too");
        key(LUPA(),20000,FP); key(LUPA()|0x200,21000,FP); key(LUPA(),22000,FP); key(0,23000,FP); check(calls.isEmpty(),"nothing loaded (cancelled)");
        System.out.println("4) another button already held at the start");
        key(0x200,30000,FP); key(LUPA()|0x200,30100,FP); key(0,33500,FP); check(calls.isEmpty(),"nothing loaded");
        System.out.println("5) more than 60 s");
        key(LUPA(),40000,FP); key(0,101000,FP); check(calls.isEmpty(),"nothing loaded");
        System.out.println("6) frame outside the button task stack");
        key(LUPA(),50000,0x9F1C77E4); key(0,53000,0x9F1C77E4); check(calls.isEmpty(),"does nothing but store the map");
        System.out.println("7) hold 2.5 s and release: loads the real module (malloc misaligned +2)");
        mallocShift=2;
        key(LUPA(),60000,FP); key(LUPA(),61000,FP); key(0,62500,FP);
        System.out.println("  calls: "+calls);
        int e=mem.load32(0x9E51AB20+0x65*4);
        check(e!=0x001AB50A && mem.load32(e-0x20)==0x5253444D,"entry 0x65 hooked to the resident module ("+Integer.toHexString(e)+")");
        int nw=0; for(int s: sl) if(mem.load32(0x9E51AE84+s)!=UPD_ORIG) nw++; check(nw==3,"3 TftTask entries wrapped");
        check((st(2)&4)!=0,"marked as loaded");
        String log=written.containsKey("A:\\LOGS\\D600INST.TXT")?written.get("A:\\LOGS\\D600INST.TXT").toString():"(sin log)";
        System.out.println("  D600INST.TXT:\n"+log.replace("\r\n","\n    ").replaceAll("^","    "));
        check(log.contains("P9 installation finished") && st(3)!=0,"installation complete and callback registered ("+Integer.toHexString(st(3))+")");
        System.out.println("8) another long press: no reload, writes the text log");
        calls.clear(); key(LUPA(),70000,FP); key(0,73000,FP);
        check(!calls.toString().contains("stat") && !calls.toString().contains("malloc 11") && written.containsKey("A:\\LOGS\\D600PK.TXT") && !calls.toString().contains("L1BUF"),"log only ("+calls+")");
        int upd=mem.load32(0x9E51AE84+0x124);

        System.out.println("9) peaking from the new address vs the native reference");
        byte[] f=Files.readAllBytes(Paths.get(a[0]));
        int Y=0x9E015E00, CB=0x9E060E00, CR=0x9E086600, D=0x9E26E000, P=0x9E100000;
        mem.store32(D+0x28,0x1E015E00); mem.store32(D+0x2C,0x1E060E00); mem.store32(D+0x30,0x1E086600); mem.store32(D+8,640); mem.store32(D+12,480); mem.store32(P,D);
        mem.store32(0x40040300,0xC0000000); mem.store32(CLK,80000);
        for(int i=0;i<f.length;i++) mem.store8(Y+i,f[i]&0xFF);
        for(int i=0;i<480*320;i++){ mem.store8(CB+i,128); mem.store8(CR+i,128); }
        cpu.setReg(4,P); cpu.setReg(15,SP0); long steps=run(upd);
        check(cpu.getReg(4)==0x55,"original Update_Layer1 called afterwards");
        byte[] ry=Files.readAllBytes(Paths.get(a[1]+"Y")), rcb=Files.readAllBytes(Paths.get(a[1]+"Cb")), rcr=Files.readAllBytes(Paths.get(a[1]+"Cr"));
        int by=0,bc=0,marked=0; for(int i=0;i<ry.length;i++){ if(mem.loadUnsigned8(Y+i)!=(ry[i]&0xFF)) by++; if(mem.loadUnsigned8(Y+i)!=(f[i]&0xFF)) marked++; }
        for(int i=0;i<rcb.length;i++){ if(mem.loadUnsigned8(CB+i)!=(rcb[i]&0xFF)) bc++; if(mem.loadUnsigned8(CR+i)!=(rcr[i]&0xFF)) bc++; }
        check(by==0&&bc==0&&marked>0,"image identical to native (Y diffs "+by+", chroma "+bc+", marked pixels "+marked+", instructions "+steps+")");

        System.out.println("9c) brightness threshold (automatic) on a noisy image: 3 images vs native bench");
        byte[] fn=Files.readAllBytes(Paths.get(a[2]));
        for(int k=0;k<3;k++){ for(int i=0;i<fn.length;i++) mem.store8(Y+i,fn[i]&0xFF); for(int i=0;i<480*320;i++){ mem.store8(CB+i,128); mem.store8(CR+i,128);} cpu.setReg(4,P); cpu.setReg(15,SP0); run(upd); }
        byte[] ny=Files.readAllBytes(Paths.get(a[3]+"Y")), ncr=Files.readAllBytes(Paths.get(a[3]+"Cr"));
        int dy=0,dc=0,mk=0; for(int i=0;i<ny.length;i++) if(mem.loadUnsigned8(Y+i)!=(ny[i]&0xFF)) dy++; for(int i=0;i<ncr.length;i++){ if(mem.loadUnsigned8(CR+i)!=(ncr[i]&0xFF)) dc++; if((ncr[i]&0xFF)==240) mk++; }
        check(dy==0&&dc==0&&mk>0,"identical to native (Y diffs "+dy+", Cr "+dc+", marked chroma pixels "+mk+")");
        System.out.println("9d) long press in Live View: log + capture without marks");
        for(int i=0;i<fn.length;i++) mem.store8(Y+i,fn[i]&0xFF);
        updFn=upd; frameY=fn; frameOnDelay=true; calls.clear(); written.clear(); ndly=0; key(LUPA(),96000,FP); key(0,99000,FP); frameOnDelay=false;
        String pk=written.getOrDefault("A:\\LOGS\\D600PK.TXT",new StringBuilder("(nada)")).toString();
        System.out.println("    "+pk.replace("\r\n","\n    "));
        StringBuilder cap=written.get("A:\\LOGS\\CAP01.BIN"); int capdiff=-1;
        if(cap!=null && cap.length()==fn.length){ capdiff=0; for(int i=0;i<fn.length;i++) if((cap.charAt(i)&0xFF)!=(fn[i]&0xFF)) capdiff++; }
        check(capdiff==0,"CAP01.BIN = original image without marks ("+(cap==null?"missing":cap.length()+" bytes, diffs "+capdiff)+"), waits "+ndly);
        System.out.println("9b) peaking already installed (e.g. from the menu) and long press with fresh state");
        calls.clear(); freshStack(); key(LUPA(),90000,FP); key(0,93000,FP);
        String lg=written.get("A:\\LOGS\\D600INST.TXT").toString();
        check(lg.contains("already installed") && mem.load32(0x9E51AB20+0x65*4)==e && !calls.toString().contains("L1BUF"),"no reinstall ("+calls+")");
        calls.clear(); key(LUPA(),95000,FP); key(0,98000,FP);
        System.out.println("  D600PK.TXT tras la imagen:\n    "+written.get("A:\\LOGS\\D600PK.TXT").toString().replace("\r\n","\n    "));
        System.out.println("10) bad packages (fresh state each time)");
        heap=0x9E780000; mallocShift=0;
        byte[] bad=mod.clone(); bad[100]^=1; files.put(APP,bad); calls.clear(); freshStack(); key(LUPA(),1000,FP); key(0,4000,FP);
        check(calls.contains("close") && (st(2)&4)==0,"bad checksum: read but not run ("+calls+")");
        byte[] old=mod.clone(); old[2]=0x41; old[3]=0x50; files.put(APP,old); calls.clear(); freshStack(); key(LUPA(),1000,FP); key(0,4000,FP);
        check((st(2)&4)==0,"old D6AP header: rejected");
        files.put(APP,bad); freshStack(); for(int k=0;k<5;k++){ key(LUPA(),1000+k*10000,FP); key(0,4000+k*10000,FP); }
        int nm=0; for(String c: calls) if(c.startsWith("malloc")) nm++; System.out.println("  mallocs in this batch: "+nm);
        check((st(2)&0xF00)==0x300,"at most 3 attempts with memory");

        System.out.println("11) registered callback: the long press calls it instead of loading");
        int CBF=0x9E790010; mem.store32(CBF-4,0x44364342);
        mem.store16(CBF,0x9F80); mem.store32(CBF+2,0x9E790100); mem.store16(CBF+6,0x1404); mem.store16(CBF+8,0x9720); // ldi:32 #m,r0 ; st r4,@r0 (0x1404) ; ret
        freshStack(); key(0,0,FP); mem.store32(FP+8+12,CBF); calls.clear(); key(LUPA(),1000,FP); key(0,4000,FP);
        check(mem.load32(0x9E790100)==1 && calls.isEmpty(),"callback called with 1, no card access");
        mem.store32(CBF-4,0); key(LUPA(),11000,FP); key(0,14000,FP);
        check(st(3)==0,"callback without signature: dropped");

        System.out.println(failures==0?"ALL OK":"FAILURES: "+failures);
    }
    static int LUPA(){ return 0x04000000; }
}
