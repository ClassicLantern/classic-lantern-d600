import com.nikonhacker.emu.*;
import com.nikonhacker.emu.memory.*;
import com.nikonhacker.emu.peripherials.interruptController.fr.FrInterruptController;
import com.nikonhacker.disassembly.fr.FrCPUState;
import java.nio.file.*;
/* Runs the REAL patched code at the 3 button-task sites (needs the decrypted, patched B image: -Dbimage=...). */
public class SiteTest {
    static DebuggableMemory mem; static FrCPUState cpu; static FrEmulator emu; static int fails=0, nk=0; static int[] keys;
    static final int FP=0x9F1D77E4;
    static void run(int from,int stop) throws Exception {
        cpu.pc=from; long n=0;
        while(cpu.pc!=stop){
            if(cpu.pc==0x00116CC6){ cpu.pc=cpu.getReg(FrCPUState.RP); continue; }
            if(cpu.pc==0x001169DC){ cpu.setReg(4,keys[Math.min(nk++,keys.length-1)]); cpu.pc=cpu.getReg(FrCPUState.RP); continue; }
            emu.onClockTick(); if(++n>2_000_000) throw new RuntimeException("does not arrive, pc="+Integer.toHexString(cpu.pc));
        }
    }
    static void chk(boolean c,String s){ System.out.println((c?"  ok: ":"  FAIL: ")+s); if(!c) fails++; }
    public static void main(String[] a) throws Exception {
        mem=new DebuggableMemory(false); mem.setLogMemoryMessages(false);
        byte[] b=Files.readAllBytes(Paths.get(System.getProperty("bimage","b910104a.bin")));
        for(int i=0;i<b.length;i+=4) mem.store32(0x40000+i,((b[i]&0xFF)<<24)|((b[i+1]&0xFF)<<16)|((b[i+2]&0xFF)<<8)|(b[i+3]&0xFF));
        cpu=new FrCPUState(0x1124D0); Platform pf=new Platform(new MasterClock()); pf.setCpuState(cpu); pf.setMemory(mem);
        emu=new FrEmulator(pf); emu.setContext(mem,cpu,new FrInterruptController(pf));
        mem.store32(0x68003940,5000);
        System.out.println("site 1 (0x1124D0-0x1124E0)");
        for(int i=0;i<16;i++) cpu.setReg(i,0x70700000+i); cpu.setReg(14,FP); cpu.setReg(15,0x9F1D7700);
        keys=new int[]{0x04000000}; nk=0; run(0x1124D0,0x1124E0);
        chk(mem.load32(0x9E3D280C)==0x04000000 && cpu.getReg(4)==0x04000000,"map stored and R4 intact (used at 0x1124E8)");
        chk(cpu.getReg(15)==0x9F1D7700 && cpu.getReg(14)==FP,"stack and R14 intact");
        chk(mem.load32(FP+8)==0x4C555041 && (mem.load32(FP+16)&1)==1,"loader state at the top of the stack: press recorded");
        System.out.println("site 2 (loop 0x112E32-0x112E52 until the map is stable)");
        cpu.setReg(9,0); cpu.setReg(11,0x123); cpu.setReg(15,0x9F1D7700);
        keys=new int[]{0x04000000,0,0}; nk=0;
        mem.store8(0x9E3D283C,0); mem.store8(0x9E3D283B,0);
        cpu.pc=0x112E3C; run(0x112E3C,0x112E70);
        chk(nk==3 && mem.load32(0x9E3D280C)==0 && cpu.getReg(9)==0 && cpu.getReg(11)==0,"the loop behaves as before (3 reads, exits with R9=R11=0)");
        System.out.println("site 3 (0x114A10-0x114A22)");
        cpu.setReg(15,0x9F1D7700); keys=new int[]{0x00000200}; nk=0; run(0x114A10,0x114A22);
        chk(mem.load32(0x9E3D280C)==0x200 && cpu.getReg(9)==0x200,"map stored, R9 correct");
        System.out.println(fails==0?"ALL OK":"FAILURES "+fails);
    }
}
