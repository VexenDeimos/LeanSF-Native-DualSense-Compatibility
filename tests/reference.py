import hashlib, struct, sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
assert len(b)==1390592
assert hashlib.sha256(b).hexdigest()=='5f62a2ae9f7e416205b8eb80076696199b0a515107790bc93cdc80e044b6c5fc'
u16=lambda off:struct.unpack_from('<H',b,off)[0]
u32=lambda off:struct.unpack_from('<I',b,off)[0]
u64=lambda off:struct.unpack_from('<Q',b,off)[0]
nt=u32(0x3c); assert b[:2]==b'MZ' and b[nt:nt+4]==b'PE\0\0' and u16(nt+4)==0x8664
opt=nt+24;assert u16(opt)==0x20b and u32(opt+56)==0x166000 and u32(opt+120)==0x141ddc
sec=opt+u16(nt+20)
def file_offset(rva):
    for i in range(u16(nt+6)):
        s=sec+i*40; va=u32(s+12);size=u32(s+16);raw=u32(s+20)
        if va<=rva<va+size:return raw+rva-va
    raise ValueError(hex(rva))
d=file_offset(0x141ddc); assert struct.unpack_from('<5I',b,d)==(0x142688,0,0,0x1429f0,0xdc718)
t=file_offset(0x142688);assert u64(t)==0x8000000000000002 and u64(t+8)==0
n=file_offset(0x1429f0);assert b[n:n+14]==b'XINPUT1_4.dll\0'
s=file_offset(0xcfd2d);assert b[s:s+6]==bytes.fromhex('ff 25 e5 c9 00 00')
assert 0xcfd2d+6+struct.unpack_from('<i',b,s+2)[0]==0xdc718
print('Exact LeanSF 2.7.2 SHA256, PE import descriptor, ordinal and IAT jump verified')
# Exact reference instruction locations: verify their RIP-relative targets, not merely their bytes.
def rel(insn, length, disp, target):
    off=file_offset(insn);actual=insn+length+struct.unpack_from('<i',b,off+disp)[0]
    assert actual==target,(hex(insn),hex(actual),hex(target))
assert b[file_offset(0x637f9):file_offset(0x637f9)+7]==bytes.fromhex('48 8d 98 a8 95 d0 04') # base-relative game slot LEA
assert b[file_offset(0x63805):file_offset(0x63805)+6]==bytes.fromhex('48 05 f0 ef eb 01')
rel(0x6398d,7,3,0x14df48)
rel(0x63994,7,3,0x8a320)
rel(0x8a35b,7,2,0x14d87c)
rel(0x8a36c,6,2,0x14d880)
rel(0x8a37a,6,2,0x14d884)
rel(0x8a3a8,7,2,0x14d888)
rel(0x8a3c2,7,3,0x14d88c)
rel(0x62f0d,7,3,0x14de66)
rel(0x8ac5e,6,2,0x14de6d)
rel(0x874ca,6,2,0x14de6d)
rel(0x7a016,7,3,0x14def8)
rel(0x58b6c,6,2,0x14def8)
rel(0x43a86,6,2,0x14deec)
rel(0x8a8bd,7,3,0x14df8f)
rel(0x8b381,7,2,0x14df8f)
rel(0x7a9d1,7,3,0x14de67)
rel(0x5290c,7,3,0x14d720)
for rva,hexbytes in [(0x5895a,'8b 8f 1c 05 00 00'),(0x58960,'44 8b 87 24 05 00 00'),(0x58967,'44 8b 97 28 05 00 00'),(0x5896e,'44 8b 9f 48 05 00 00')]:
    expected=bytes.fromhex(hexbytes); off=file_offset(rva); assert b[off:off+len(expected)]==expected
print('Favorites, inspect/modify, navigation, confirmation and updated binding references verified')
rel(0x8ac64,7,3,0x14dc5c)
rel(0x8ac6b,6,2,0x14df8d)
rel(0x8af0b,7,2,0x14dc58)
rel(0x8af18,7,3,0x14df8d)
rel(0x8af21,7,3,0x14df8d)
print('Layout configuration and grid state verified')
rel(0x8b362,7,2,0x14dc64) # native message box preference
rel(0x48d5e,7,2,0x14df8f) # inline confirm prompt branch
for rva, value in [(0xfef20,b'LMB'),(0xfef24,b'PAY'),(0xfef28,b'RMB'),(0xfef2c,b'REVERT'),(0xfef38,b'KEEP EDITING')]:
    off=file_offset(rva);assert b[off:off+len(value)+1]==value+b'\0'
rel(0x48d6f,7,3,0xfef20)
rel(0x48d76,7,3,0xfef24)
rel(0x48d87,7,3,0xfef28)
rel(0x48d8e,7,3,0xfef2c)
rel(0x48dcc,8,4,0xfef38)
print('New inline confirmation branch and prompt labels verified')
rel(0x58bfb,7,3,0x1036e8)
rel(0x58c79,5,1,0x438a0)
assert b[file_offset(0x842b4):file_offset(0x842b4)+4]==bytes.fromhex('48 ff 60 10')
assert b[file_offset(0x93710):file_offset(0x93710)+4]==bytes.fromhex('48 83 c1 08')
rel(0x93714,5,1,0x8a540)
assert struct.unpack_from('<6Q',b,file_offset(0x1036e8))==tuple(0x180000000+x for x in (0x92840,0x92840,0x93710,0x95bd0,0x92df0,0x94630))
print('Queued ModUI callable, invocation slot and original Tick target verified')
