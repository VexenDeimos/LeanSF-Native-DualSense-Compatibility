"""Validate the original release on disk. Read-only, no Starfield installation needed."""
import hashlib, struct, sys
from pathlib import Path
if not __debug__:
    raise SystemExit("Run without -O to enable the reference checks.")
if len(sys.argv)!=2:
    raise SystemExit('Usage: python tests/reference.py PATH/TO/LeanSF.dll')
b=Path(sys.argv[1]).read_bytes()
sha=hashlib.sha256(b).hexdigest()
if len(b)==1390592 and sha=='5f62a2ae9f7e416205b8eb80076696199b0a515107790bc93cdc80e044b6c5fc':
    version='2.7.2'
    image,directory,table,name,iat,stub=0x166000,0x141ddc,0x142688,0x1429f0,0xdc718,0xcfd2d
elif len(b)==1590272 and sha=='d98e46a2e28bf15c03f75239fe65e37f893205700b495c0b5ad4ee145bd9c508':
    version='2.9.0'
    image,directory,table,name,iat,stub=0x197000,0x16f7b8,0x170070,0x1703f0,0x101728,0xf3d2d
else:
    raise SystemExit('Unreviewed original LeanSF.dll SHA256 '+sha)
u16=lambda off:struct.unpack_from('<H',b,off)[0]
u32=lambda off:struct.unpack_from('<I',b,off)[0]
u64=lambda off:struct.unpack_from('<Q',b,off)[0]
nt=u32(0x3c); assert b[:2]==b'MZ' and b[nt:nt+4]==b'PE\0\0' and u16(nt+4)==0x8664
opt=nt+24;assert u16(opt)==0x20b
sec=opt+u16(nt+20)
def file_offset(rva):
    for i in range(u16(nt+6)):
        s=sec+i*40; va=u32(s+12);size=u32(s+16);raw=u32(s+20)
        if va<=rva<va+size:return raw+rva-va
    raise ValueError(hex(rva))

def exact(rva,data):
    offset=file_offset(rva)
    assert b[offset:offset+len(data)]==data,hex(rva)

def rel(insn, length, disp, target):
    off=file_offset(insn);actual=insn+length+struct.unpack_from('<i',b,off+disp)[0]
    assert actual==target,(hex(insn),hex(actual),hex(target))

assert u32(opt+56)==image and u32(opt+120)==directory
assert u32(sec+12)==0x1000 and u32(sec+20)==0x400
assert struct.unpack_from('<5I',b,file_offset(directory))==(table,0,0,name,iat)
t=file_offset(table)
assert u64(t)==0x8000000000000002 and u64(t+8)==0
exact(name,b'XINPUT1_4.dll\0')
exact(stub,b'\xff\x25')
rel(stub,6,2,iat)
print('Verified LeanSF',version,'SHA256, PE import descriptor, ordinal and IAT jump')
if version=='2.7.2':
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
else:
    for poll in (0x9671d,0x967db):
        exact(poll,b'\xe8')
        rel(poll,5,1,stub)
    exact(0x76e99,bytes.fromhex('48 8d 98 a8 95 d0 04'))
    exact(0x76ea5,bytes.fromhex('48 05 f0 ef eb 01'))
    rel(0x7702d,7,3,0x17c750)
    rel(0x77034,7,3,0xab650)
    for loc,length,disp,target in [
        (0xab68b,7,2,0x17bf0c),(0xab69c,6,2,0x17bf10),(0xab6aa,6,2,0x17bf14),
        (0xab6d8,7,2,0x17bf18),(0xab6f2,7,3,0x17bf1c),
        (0x761ed,7,3,0x17c50e),(0xabf8e,6,2,0x17c66d),(0xa7daa,6,2,0x17c66d),
        (0x96071,7,3,0x17c50f),(0xabbed,7,3,0x17c79d),(0xac6b1,7,2,0x17c79d),
        (0x94805,7,3,0x17c700),(0x6b49c,6,2,0x17c700),(0x47966,6,2,0x17c6f4),
        (0xabf94,7,3,0x17c328),(0xabf9b,6,2,0x17c767),(0xac23b,7,2,0x17c324),
        (0xac248,7,3,0x17c767),(0xac251,7,3,0x17c767),(0xac692,7,2,0x17c330),
        (0x6260c,7,3,0x17bdb0)]:
        rel(loc,length,disp,target)
    exact(0x94834,bytes.fromhex('f0 01 10'))
    for rva,opcode,field in [(0x6b28a,'8b 8f',0x17c308),(0x6b290,'44 8b 87',0x17c310),
                            (0x6b297,'44 8b 97',0x17c314),(0x6b29e,'44 8b 9f',0x17c334)]:
        exact(rva,bytes.fromhex(opcode)+struct.pack('<I',field-0x17bdb0))
    print('Verified poll sites, Favorites, controller fields, wheel, grid and both confirmation states')
    rel(0x52c21,6,2,0x127cb8)
    rel(0x52ca3,6,2,0x127cbc)
    exact(0x127cb8,b'LMB\0RMB\0')
    for call in (0x52bb4,0x52c4e,0x52ccd,0x536ce,0x63013):
        rel(call,5,1,0x7a760)
    rel(0x7a798,7,3,0x17c508)
    rel(0x7a7b1,5,1,0x96c40)
    rel(0x96ca3,7,3,0x1278d0)
    rel(0x96ad9,7,3,0x17c508)
    imagebase=u64(opt+24)
    labels=[(4096,'A'),(8192,'B'),(16384,'X'),(32768,'Y'),(256,'LB'),(512,'RB'),
            (65536,'LT'),(131072,'RT'),(64,'LS'),(128,'RS'),(1,'UP'),(2,'DOWN'),
            (4,'LEFT'),(8,'RIGHT'),(16,'START'),(32,'VIEW')]
    for i,(mask,label) in enumerate(labels):
        item=file_offset(0x1278d0+16*i)
        assert u32(item)==mask
        exact(u64(item+8)-imagebase,label.encode('ascii')+b'\0')
    for rva,action in [(0x127d38,'PAY'),(0x127d3c,'REVERT'),(0x127d48,'KEEP EDITING'),
                       (0x127d58,'SELECT'),(0x127d60,'BACK'),(0x127d68,'DONE'),
                       (0x127d70,'LAYOUT'),(0x127de0,'MODIFY')]:
        exact(rva,action.encode('ascii')+b'\0')
    print('Verified mouse/keyboard and controller prompt routing, all 16 button names and 8 menu actions')
    rel(0x6b52b,7,3,0x12e970)
    rel(0x6b5a9,5,1,0x47780)
    exact(0xa1964,bytes.fromhex('48 ff 60 10'))
    exact(0xb7660,bytes.fromhex('48 83 c1 08'))
    rel(0xb7664,5,1,0xab870)
    methods=0xb6770,0xb6770,0xb7660,0xb9ae0,0xb6d20,0xb84d0
    assert struct.unpack_from('<6Q',b,file_offset(0x12e970))==tuple(imagebase+x for x in methods)
    print('Verified the queued menu task, invocation slot and original Tick target')
