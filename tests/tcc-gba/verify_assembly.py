#!/usr/bin/env python3
"""Thumb-1 static verifier plus Unicorn execution of a compiled probe."""
import argparse, os, subprocess, tempfile
from pathlib import Path

def run(args):
    return subprocess.run(args, check=True, text=True, capture_output=True).stdout

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("object",type=Path)
    ap.add_argument("--function",default="gba_add4")
    ap.add_argument("--args",default="1,2,3,4")
    ap.add_argument("--expected",type=lambda x:int(x,0),default=None)
    ns=ap.parse_args()
    try:
        from capstone import Cs,CS_ARCH_ARM,CS_MODE_THUMB,CS_MODE_LITTLE_ENDIAN
        from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_LITTLE_ENDIAN
        from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3,UC_ARM_REG_SP,UC_ARM_REG_LR
    except ImportError as exc:
        raise SystemExit("Install: python3 -m pip install capstone unicorn") from exc
    obj=ns.object.resolve()
    nm=run([os.environ.get("NM","arm-none-eabi-nm"),"-S","--defined-only",str(obj)])
    sym=None
    for line in nm.splitlines():
        f=line.split()
        if len(f)>=4 and f[3]==ns.function: sym=(int(f[0],16),int(f[1],16))
    if sym is None: raise SystemExit("function missing or no symbol size: "+ns.function)
    off,size=sym
    with tempfile.TemporaryDirectory() as td:
        raw=Path(td)/"text.bin"
        subprocess.run([os.environ.get("OBJCOPY","arm-none-eabi-objcopy"),"--dump-section",f".text={raw}",str(obj)],check=True)
        code=raw.read_bytes()
    if off+size>len(code): raise SystemExit("symbol range outside .text")
    body=code[off:off+size]
    md=Cs(CS_ARCH_ARM,CS_MODE_THUMB|CS_MODE_LITTLE_ENDIAN)
    ins=list(md.disasm(body,0x10000+off))
    if sum(i.size for i in ins)!=len(body): raise SystemExit("incomplete Thumb disassembly")
    thumb1 = {
        "adc","add","and","asr","b","bic","bl","bx","cmn","cmp","eor",
        "ldmia","ldr","ldrb","ldrh","ldrsb","ldrsh","lsl","lsr","mov",
        "mul","mvn","neg","orr","pop","push","ror","sbc","stmia","str",
        "strb","strh","sub","swi","tst",
    }
    for i in ins:
        mnemonic=i.mnemonic.lower()
        if mnemonic.endswith("s") and mnemonic[:-1] in thumb1:
            mnemonic=mnemonic[:-1]
        branch=(mnemonic=="b" or (mnemonic.startswith("b") and mnemonic[1:] in {
            "cc","cs","eq","ge","gt","hi","hs","le","lo","ls","lt","mi","ne","pl","vc","vs"
        }))
        if mnemonic not in thumb1 and not branch:
            raise SystemExit(f"not in ARMv4T Thumb-1 allowlist: {mnemonic} {i.op_str} at {i.address:#x}")
        if i.size not in (2,4) or (i.size==4 and mnemonic!="bl"):
            raise SystemExit(f"not Thumb-1 encoding: {mnemonic} {i.op_str} ({i.size} bytes)")
    args=[int(x.strip(),0) for x in ns.args.split(",") if x.strip()]
    if len(args)>4: raise SystemExit("max four register arguments")
    args=(args+[0]*4)[:4]
    codebase,stack,stop=0x10000,0x200000,0x300000
    uc=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_LITTLE_ENDIAN)
    uc.mem_map(codebase,0x10000); uc.mem_write(codebase,code)
    uc.mem_map(stack,0x10000); uc.mem_map(stop,0x1000)
    uc.mem_write(stop,b"\x70\x47") # bx lr
    for reg,val in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),args):
        uc.reg_write(reg,val&0xffffffff)
    uc.reg_write(UC_ARM_REG_SP,stack+0x8000); uc.reg_write(UC_ARM_REG_LR,stop|1)
    uc.emu_start((codebase+off)|1,stop,count=10000)
    actual=uc.reg_read(UC_ARM_REG_R0)&0xffffffff
    expected=ns.expected if ns.expected is not None else sum(args)&0xffffffff
    if actual!=expected: raise SystemExit(f"emulation mismatch: got {actual:#x}, expected {expected:#x}")
    print(f"PASS {ns.function}: {len(ins)} Thumb instructions; result={actual:#x}")
    for i in ins: print(f"  {i.address:08x}: {i.mnemonic} {i.op_str}".rstrip())
if __name__=="__main__": main()
