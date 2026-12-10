"""Create distribution files in web/downloads from a verified local raw image."""
from pathlib import Path
import hashlib
import zipfile
root=Path(__file__).resolve().parents[1]
src=root/"build/novaos-i386-bios.img"
raw=src.read_bytes()
if len(raw)!=1_048_576 or raw[510:512]!=b"\x55\xaa":
    raise SystemExit("Build the expected legacy BIOS image first.")
dest=root/"web/downloads"
dest.mkdir(exist_ok=True)
name="novaos-i386-bios.img"
(dest/name).write_bytes(raw)
descriptor=(
    '# Disk DescriptorFile\nversion=1\nencoding="UTF-8"\n'
    'CID=4e4f5641\nparentCID=ffffffff\ncreateType="monolithicFlat"\n\n'
    f'RW {len(raw)//512} FLAT "{name}" 0\n\n'
    'ddb.adapterType = "ide"\nddb.geometry.cylinders = "32"\n'
    'ddb.geometry.heads = "4"\nddb.geometry.sectors = "16"\n'
)
def member(z,name,data):
    info=zipfile.ZipInfo(name)
    info.compress_type=zipfile.ZIP_DEFLATED
    z.writestr(info,data)
usb=dest/"novaos-i386-bios-image.zip"
with zipfile.ZipFile(usb,"w") as z:
    member(z,name,raw)
vm=dest/"novaos-virtualbox-candidate.zip"
with zipfile.ZipFile(vm,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    member(z,"novaos.vmdk",descriptor)
    member(z,name,raw)
    member(z,"README.txt","VirtualBox candidate; not verified in VirtualBox. Extract both disk files together. "
               "Attach novaos.vmdk to a fresh isolated x86 VM in legacy BIOS mode (EFI off), with no host disk access. "
               "This is an experimental console, not a full OS. Do not attach the host disk.\n")
with zipfile.ZipFile(vm) as z:
    assert z.testzip() is None and z.read(name)==raw
    assert f'RW {len(raw)//512} FLAT "{name}" 0' in z.read("novaos.vmdk").decode()
(dest/"SHA256SUMS.txt").write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in [dest/name,usb,vm]))
print((dest/"SHA256SUMS.txt").read_text(),end="")
