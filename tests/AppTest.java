import com.nikonhacker.emu.*;
import com.nikonhacker.emu.memory.*;
import com.nikonhacker.emu.peripherials.interruptController.fr.FrInterruptController;
import com.nikonhacker.disassembly.fr.FrCPUState;
import java.nio.file.*;
import java.util.*;
/* Classic Lantern D600: runs any app package through the real loader on the NikonHacker FR emulator.
   Simulates CF_*, movie_malloc and the OS calls. Usage: java -Droot=<repo dir> AppTest APP.BIN ["text expected after 1st press"] ["after 2nd press"] */
public class AppTest {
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
    static java.util.List<String[]> dirList=new java.util.ArrayList<>(); static int dirPos=0;
    static boolean intercept(){
        int pc=cpu.pc;
        if(pc==0x0016E5DC){ // CF_opendir(path, &dir): list children of path from the simulated card
            String p=cstr(cpu.getReg(4)).toUpperCase()+"\\"; calls.add("opendir "+p);
            java.util.TreeMap<String,String> ch=new java.util.TreeMap<>();
            for(String k: files.keySet()){ String K=k.toUpperCase(); if(K.startsWith(p)){ String rest=K.substring(p.length()); int i=rest.indexOf('\\'); if(i<0) ch.put(rest,"f"); else ch.put(rest.substring(0,i),"d"); } }
            if(ch.isEmpty()){ ret(-5); return true; }
            dirList.clear(); dirList.add(new String[]{".","d"}); dirList.add(new String[]{"..","d"});
            for(java.util.Map.Entry<String,String> e: ch.descendingMap().entrySet()) dirList.add(new String[]{e.getKey(),e.getValue()});  // unsorted on purpose
            dirPos=0; mem.store32(cpu.getReg(5),1); ret(0); return true; }
        if(pc==0x0016E648){ // CF_readdir(dir, entry)
            if(dirPos>=dirList.size()){ ret(0x80000030); return true; }
            String[] e=dirList.get(dirPos++); int b=cpu.getReg(5);
            for(int i=0;i<0x220;i++) mem.store8(b+i,0x5A);
            for(int i=0;i<e[0].length();i++) mem.store8(b+i,e[0].charAt(i)); mem.store8(b+e[0].length(),0);
            mem.store8(b+0x20E,e[1].equals("d")?0x10:0x20); ret(0); return true; }
        if(pc==0x0016E67C){ calls.add("closedir"); ret(0); return true; }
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
        files.put("A:\\D600MOD\\D600APP.BIN",Files.readAllBytes(Paths.get(a[0])));
        // extra card files: -Dfiles="A:\\D600MOD\\APPS.TXT=path;A:\\D600MOD\\APPS\\X.BIN=path"
        for(String kv: System.getProperty("files","").split(";")) if(kv.contains("=")){ String[] p=kv.split("=",2); files.put(p[0],Files.readAllBytes(Paths.get(p[1]))); }
        // firmware tables used by apps that hook the display (focus peaking)
        mem.store32(0x9E51AB20+0x65*4,0x001AB50A);
        for(int i=0;i<3*0x268;i+=4) mem.store32(0x9E51AE84+i,0x001C7000);
        for(int s0: new int[]{0x124,0x1D4,0x22C}) mem.store32(0x9E51AE84+s0,UPD_ORIG);
        String expect1=a.length>1?a[1]:null, expect2=a.length>2?a[2]:null;
        System.out.println("1) first long press: the loader runs the app "+a[0]);
        freshStack(); mallocShift=2; key(LUPA(),1000,FP); key(0,3500,FP);
        System.out.println("  calls: "+calls);
        check((st(2)&4)!=0,"app ran (marked as loaded)");
        for(java.util.Map.Entry<String,StringBuilder> e: written.entrySet()) System.out.println("  "+e.getKey()+":\n    "+e.getValue().toString().replace("\r\n","\n    "));
        if(expect1!=null) check(written.toString().contains(expect1),"output contains \""+expect1+"\"");
        System.out.println("2) second long press: callback (if the app registered one), no card read");
        calls.clear(); key(LUPA(),10000,FP); key(0,12500,FP);
        System.out.println("  calls: "+calls+", callback "+Integer.toHexString(st(3)));
        check(!calls.toString().contains("stat"),"app not loaded again");
        for(java.util.Map.Entry<String,StringBuilder> e: written.entrySet()) System.out.println("  "+e.getKey()+":\n    "+e.getValue().toString().replace("\r\n","\n    "));
        if(expect2!=null) check(written.toString().contains(expect2),"output contains \""+expect2+"\"");
        System.out.println(failures==0?"ALL OK":"FAILURES: "+failures);
    }
    static int LUPA(){ return 0x04000000; }
}
