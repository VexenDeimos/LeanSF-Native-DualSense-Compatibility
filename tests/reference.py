import hashlib, struct, sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
assert len(b)==1390080
assert hashlib.sha256(b).hexdigest()=='360cf7ba2dce064352d94f3bf477664cdfdf5e265cfe9169eb51eee9b3140a2e'
u16=lambda off:struct.unpack_from('<H',b,off)[0]
u32=lambda off:struct.unpack_from('<I',b,off)[0]
u64=lambda off:struct.unpack_from('<Q',b,off)[0]
nt=u32(0x3c); assert b[:2]==b'MZ' and b[nt:nt+4]==b'PE\0\0' and u16(nt+4)==0x8664
opt=nt+24;assert u16(opt)==0x20b and u32(opt+56)==0x166000 and u32(opt+120)==0x141d5c
sec=opt+u16(nt+20)
def file_offset(rva):
    for i in range(u16(nt+6)):
        s=sec+i*40; va=u32(s+12);size=u32(s+16);raw=u32(s+20)
        if va<=rva<va+size:return raw+rva-va
    raise ValueError(hex(rva))
d=file_offset(0x141d5c); assert struct.unpack_from('<5I',b,d)==(0x142608,0,0,0x142970,0xdc718)
t=file_offset(0x142608);assert u64(t)==0x8000000000000002 and u64(t+8)==0
n=file_offset(0x142970);assert b[n:n+14]==b'XINPUT1_4.dll\0'
s=file_offset(0xcfa8d);assert b[s:s+6]==bytes.fromhex('ff 25 85 cc 00 00')
assert 0xcfa8d+6+struct.unpack_from('<i',b,s+2)[0]==0xdc718
print('Exact LeanSF 2.7.1 SHA256, PE import descriptor, ordinal and IAT jump verified')
# Exact reference instruction locations: verify their RIP-relative targets, not merely their bytes.
def rel(insn, length, disp, target):
    off=file_offset(insn);actual=insn+length+struct.unpack_from('<i',b,off+disp)[0]
    assert actual==target,(hex(insn),hex(actual),hex(target))
rel(0x637cd,7,3,0x14df48) # original Favorites handler storage
rel(0x637d4,7,3,0x8a110)  # installed LeanSF handler
rel(0x8a14b,7,2,0x14d87c) # pad enabled
rel(0x8a15c,6,2,0x14d880) # left mask
rel(0x8a16a,6,2,0x14d884) # right mask
rel(0x8a198,7,2,0x14d888) # ADS only
rel(0x8a1b2,7,3,0x14d88c) # trigger threshold
rel(0x62d4d,7,3,0x14de66) # InspectCapturing reads inspect state
rel(0x8aa1a,6,2,0x14de6d) # modify cursor on
rel(0x872ba,6,2,0x14de6d) # modify cursor off
rel(0x79e06,7,3,0x14def8) # MouseLL wheel counter
rel(0x589ac,6,2,0x14def8) # Frame consumes wheel via exchange
rel(0x43ac6,6,2,0x14deec) # Aim grid stride
rel(0x8b0fb,7,2,0x14df8f) # fallback confirm
rel(0x7a7c1,7,3,0x14de67) # native pay/revert dialog flag
rel(0x51eec,7,3,0x14d720) # Config base passed into draw
assert b[file_offset(0x5879a):file_offset(0x5879a)+6]==bytes.fromhex('8b 8f 1c 05 00 00')
assert b[file_offset(0x587a0):file_offset(0x587a0)+7]==bytes.fromhex('44 8b 87 24 05 00 00')
assert b[file_offset(0x587a7):file_offset(0x587a7)+7]==bytes.fromhex('44 8b 97 28 05 00 00')
assert b[file_offset(0x587ae):file_offset(0x587ae)+7]==bytes.fromhex('44 8b 9f 44 05 00 00')
print('Reviewed Favorites, inspect/modify, navigation, confirmation and binding RVAs verified')

rel(0x8aa20,7,3,0x14dc5c) # original configured grid flag
rel(0x8aa27,6,2,0x14df8d) # menu initialization
rel(0x8acca,7,2,0x14dc58) # original icon/ring gate
rel(0x8acd7,7,3,0x14df8d) # existing grid flag
rel(0x8ace0,7,3,0x14df8d) # original layout toggle
print('Original Layout configuration and grid-state instruction references verified')

# The Frame lambda is unique to the queued ModUI::Tick task. Its vtable
# invocation (slot 2) is reached by SFSE Task::Run and tail-jumps to Tick.
rel(0x58a3b,7,3,0x103658)
rel(0x58ab9,5,1,0x438e0)
assert b[file_offset(0x840a4):file_offset(0x840a4)+4]==bytes.fromhex('48 ff 60 10')
assert b[file_offset(0x934d0):file_offset(0x934d0)+4]==bytes.fromhex('48 83 c1 08')
rel(0x934d4,5,1,0x8a330)
assert struct.unpack_from('<6Q',b,file_offset(0x103658))==tuple(0x180000000+x for x in (0x92600,0x92600,0x934d0,0x95990,0x92bb0,0x943f0))
print('Exact queued ModUI callable, invocation slot, and original Tick target verified')
