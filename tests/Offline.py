"""Windows offline checks. No game process, live writes or game code execution."""
import ctypes as c
from hashlib import sha256
from pathlib import Path
import os
import re
import struct
import subprocess
import sys
import tempfile
import uuid

root = Path(__file__).resolve().parents[1]
out = root / 'x64' / 'Release'
dll = out / 'PhasedTimeToggleOff.dll'
pdb = out / 'obj' / dll.stem / (dll.stem + '.pdb')
game, pdbutil = map(Path, sys.argv[1:])
if not __debug__:
    raise SystemExit('This test requires assertions')

def digest(path):
    return sha256(path.read_bytes()).hexdigest()

def check_symbols():
    raw = dll.read_bytes()
    pos = raw.index(b'RSDS', raw.index(b'PE\0\0'))
    guid = str(uuid.UUID(bytes_le=raw[pos+4:pos+20])).upper()
    age, = struct.unpack_from('<I', raw, pos+20)
    summary = subprocess.check_output([pdbutil, 'dump', '-summary', pdb], text=True)
    assert guid in summary and int(re.search(r'Age:\s*(\d+)', summary)[1]) == age
    print('PASS DLL/PDB', guid, age, digest(dll), digest(pdb))

def check_host():
    raw = (game / 'Starfield.exe').read_bytes()
    assert sha256(raw).hexdigest() == '7e9adb1414a8e1b325e5e1f097b9b17b78deb7eebeda37a333351a43a60f9d28'
    pe, = struct.unpack_from('<I', raw, 60)
    n, = struct.unpack_from('<H', raw, pe+6)
    opt, = struct.unpack_from('<H', raw, pe+20)
    sections = [struct.unpack_from('<8sIIII', raw, pe+24+opt+40*i) for i in range(n)]
    def read(rva, size):
        for _, _, base, length, offset in sections:
            if base <= rva and rva + size <= base + length:
                return raw[offset+rva-base:offset+rva-base+size]
        raise ValueError(hex(rva))
    site = 0x12BE6D8
    assert read(site,8) == bytes.fromhex('e8c3db6c0084c074')
    assert site+5+struct.unpack('<i', read(site+1,4))[0] == 0x198C2A0
    assert site+9+read(site+8,1)[0] == 0x12BE75A
    assert read(0x12BE730,5) == bytes.fromhex('e83b874900')
    assert read(0x2cd4e10,10) == bytes.fromhex('48895c240848896c2410')
    source = (root/'PhasedTimeToggleOff'/'Runtime.h').read_text()
    rvas = {key:int(addr,16) for key,addr in re.findall(r'(\w+) = (0x[\da-fA-F]+)', source)}
    assert rvas['site']==site and rvas['eligibility']==0x198C2A0
    plugin = (root/'PhasedTimeToggleOff'/'Plugin.cpp').read_text()
    entries = re.findall(r'\{(\w+)( \+ 4)?,(0x[0-9A-F]+)\}',plugin)
    assert len(entries)==10
    for name,plus,value in entries:
        assert read(rvas[name]+(4 if plus else 0),4)==struct.pack('<I',int(value,16)), name
    ssts = game/'Data'/'SFSE'/'Plugins'/'SenseStarStuffToggleOff.dll'
    assert digest(ssts)=='154bff7c6cfee0149416597b0c8627b0e9a1013e95d5100b73ed4e879a21772c'
    # Archived M34 public source. Compare the entire atomic unit, including the trailing bytes.
    for addr in (0x3ef109,0x3e8314,0x3ebe48,0x3e6116,0x12be730,
                 0x1740617,0x1742574,0x18cc85c,0x18ce010,0x177c579):
        assert not set(range(site,site+8)).intersection(range(addr,addr+7))
    print('PASS host, eligibility branch, audio entry, native signatures and SSTS site separation')

def refusals(folder):
    # Load only into this disposable Python process. SFSE callbacks must never be reached.
    os.environ['LOCALAPPDATA'] = str(folder)
    log = folder/'Starfield'/'PhasedTimeToggleOff.log'
    lib = c.WinDLL(str(dll))
    class API(c.Structure):
        _fields_ = [('sfse',c.c_uint32),('game',c.c_uint32),('interface',c.c_uint32),
                    ('query',c.c_void_p),('handle',c.c_void_p),('info',c.c_void_p)]
    data = (c.c_uint32*151).in_dll(lib,'SFSEPlugin_Version')
    assert list(data[:2]) == [1,1] and data[132] == 0x01100F40 and data[148] == 0x20150
    load = lib.SFSEPlugin_Load
    load.argtypes = [c.POINTER(API)]
    load.restype = c.c_bool
    touched = []
    @c.CFUNCTYPE(c.c_uint32)
    def handle():
        touched.append('handle')
        return 0
    @c.CFUNCTYPE(c.c_void_p,c.c_uint32)
    def query(_):
        touched.append('query')
        return None
    assert not load(None) and not log.exists()
    log.parent.mkdir()
    for key in ('sfse','game','interface','query','handle',None):
        api = API(0x20150,0x01100F40,1,c.cast(query,c.c_void_p),c.cast(handle,c.c_void_p),None)
        if key:
            setattr(api,key,0)
        log.write_text('stale'*200)
        assert not load(c.byref(api))
        result = log.read_text()
        assert 'stale' not in result and 'entry game=' in result and 'refused:' in result
        assert ('executable identity' in result)==(key is None)
    assert not touched
    print('PASS exported metadata, missing log sink, stale log, five API refusals and wrong host')

check_symbols()
check_host()
(root/'build').mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=root/'build') as td:
    refusals(Path(td))
