"""Package the GUI prototype without replacing the stable boot-console assets."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

root=Path(__file__).resolve().parents[1]
raw=(root/"build/novaos-i386-bios.img").read_bytes()
if len(raw)!=1048576 or raw[510:512]!=b"\x55\xaa":
    raise SystemExit("Build the native GUI image first.")
out=root/"build/novaos-i386-desktop-preview.zip"
with ZipFile(out,"w") as z:
    for name,payload in [
        ("novaos-i386-desktop-preview.img",raw),
        ("README.txt",b"Nova OS native GUI preview. Open a new isolated x86 legacy-BIOS VM; never attach a host disk.\n"
         b"v86 verified only. No physical PC, VirtualBox, UEFI or 64-bit verification.\n"
         b"F1 Files, F2 Terminal, F3 Settings. Esc returns home.\n"
         b"Files are embedded, read-only. No general filesystem or application support.\n")
    ]:
        i=ZipInfo(name);i.compress_type=ZIP_DEFLATED;z.writestr(i,payload)
with ZipFile(out) as z:
    assert z.testzip() is None and z.read("novaos-i386-desktop-preview.img")==raw
(root/"build"/"desktop-preview-SHA256SUMS.txt").write_text(f"{sha256(out.read_bytes()).hexdigest()}  {out.name}\n")
