from pathlib import Path
import zipfile, struct, hashlib

out = Path("build/AutoDock-NX-0.5.10-SD.zip")
nsp = Path("build/exefs.nsp").read_bytes()
magic, count, length, _ = struct.unpack_from("<4sIII", nsp)
assert magic == b"PFS0" and count == 2
start = 16 + count*24
names = nsp[start:start+length]
entries = {}
for i in range(count):
    pos, size, offset = struct.unpack_from("<QQI", nsp, 16+i*24)
    pos += start+length
    entries[names[offset:].split(b"\0")[0]] = nsp[pos:pos+size]
assert entries[b"main"][:4] == b"NSO0"
meta = entries[b"main.npdm"]
assert meta[:4] == b"META"
aci = struct.unpack_from("<I", meta, 0x70)[0]
assert meta[aci:aci+4] == b"ACI0"
assert struct.unpack_from("<Q",meta,aci+16)[0] == 0x4200000041444E58
root = "atmosphere/contents/4200000041444E58/"
ovl = Path("build/AutoDock-NX.ovl").read_bytes()
assert ovl[16:20] == b"NRO0"
aset = struct.unpack_from("<I",ovl,24)[0]
assert ovl[aset:aset+4]==b"ASET"
offset,size = struct.unpack_from("<QQ",ovl,aset+24)
assert size==0x4000 and ovl[aset+offset:aset+offset+12]==b"AutoDock NX\x00"
assert ovl[aset+offset+0x3060:aset+offset+0x3070].split(b"\x00",1)[0]==b"0.5.10"
def add_overlay(z):
    z.writestr("switch/.overlays/AutoDock-NX.ovl",ovl)
    z.write("overlay/LICENSE","config/AutoDock/overlay-GPL.txt")
    z.write("overlay/NOTICE","config/AutoDock/overlay-NOTICE.txt")
    z.write("libnx-LICENSE.md","config/AutoDock/libnx-LICENSE.md")
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    add_overlay(z)
    z.writestr(root+"exefs.nsp", nsp)
    z.writestr("config/ultrahand/notifications/", b"")
    for p in sorted(Path("sd").rglob("*")):
        if p.is_file():
            z.write(p, p.relative_to("sd"))
    z.write("LICENSE","config/AutoDock/LICENSE")
with zipfile.ZipFile(out) as z:
    assert z.testzip() is None
    assert z.read(root+"flags/boot2.flag")==b""
    assert z.read("switch/.overlays/AutoDock-NX.ovl")==ovl
print(hashlib.sha256(out.read_bytes()).hexdigest(), out)
