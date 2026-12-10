"""Build only repo-local NovaOS artifacts; never writes a physical disk."""
from pathlib import Path
from subprocess import run
import hashlib
import zlib
import os
root=Path(__file__).resolve().parents[1]
build=root/"build"
if build.is_symlink():
    raise SystemExit("Refusing a symlink build directory.")
build.mkdir(exist_ok=True)
def cmd(*args):
    run(list(args),cwd=root,check=True)
flags=["-m32","-ffreestanding","-fno-pie","-fno-pic","-fno-stack-protector","-nostdlib"]
cmd("gcc",*flags,"-c","src/entry.S","-o","build/entry.o")
cmd("gcc",*flags,"-fno-builtin","-fno-asynchronous-unwind-tables","-march=i386","-Wall","-Wextra","-Werror","-Os","-c","src/kernel.c","-o","build/kernel.o")
for unit in ("desktop","raster","workspace"):
    cmd("gcc",*flags,"-fno-builtin","-fno-asynchronous-unwind-tables","-march=i386","-Wall","-Wextra","-Werror","-Os","-c",f"src/{unit}.c","-o",f"build/{unit}.o")
cmd("ld","-m","elf_i386","-T","src/kernel.ld","-o","build/kernel.elf","build/entry.o","build/kernel.o","build/desktop.o","build/raster.o","build/workspace.o")
cmd("objcopy","-O","binary","build/kernel.elf","build/kernel.bin")
kernel=(build/"kernel.bin").read_bytes()
size=(len(kernel)+511)//512
if not 1<=size<=63:
    raise SystemExit("Kernel does not fit in the bounded boot transfer.")
legacy=["-DNOVA_LEGACY_ONLY=1"] if os.environ.get("NOVA_LEGACY_DISPLAY")=="1" else []
cmd("gcc",*flags,*legacy,f"-DKERNEL_SECTORS={size}","-c","src/boot.S","-o","build/boot.o")
cmd("ld","-m","elf_i386","-Ttext","0x7c00","--oformat","binary","-o","build/boot.bin","build/boot.o")
boot=(build/"boot.bin").read_bytes()
if len(boot)!=512 or boot[-2:]!=b"\x55\xaa":
    raise SystemExit("Invalid boot record.")
splash=zlib.decompress((root/"src/splash-vga.zlib").read_bytes())
if len(splash)!=768+320*200 or any(p>63 for p in splash[:768]):
    raise SystemExit("Invalid VGA artwork.")
palette=[tuple(splash[i:i+3]) for i in range(0,768,3)]
def closest(rgb):
    return min(range(256),key=lambda n:sum((a-b)**2 for a,b in zip(palette[n],rgb)))
cmd("gcc",*flags,f"-DGLINT={closest((16,55,63))}",f"-DDIM={closest((6,27,39))}",f"-DNIGHT={closest((0,1,4))}","-c","src/splash.S","-o","build/splash.o")
cmd("ld","-m","elf_i386","-Ttext","0","--oformat","binary","-o","build/splash-eng.bin","build/splash.o")
animation=(build/"splash-eng.bin").read_bytes()
if not 1<=len(animation)<=4096:
    raise SystemExit("Animation code must fit in its fixed transfer.")
image=boot+kernel+bytes(size*512-len(kernel))+splash.ljust(127*512,b"\0")+animation.ljust(8*512,b"\0")
image=image.ljust(1_048_576,b"\0")
out=build/"novaos-i386-bios.img"
if out.is_symlink():
    raise SystemExit("Refusing a symlink output.")
out.write_bytes(image)
digest=hashlib.sha256(image).hexdigest()
print(f"NovaOS raw image: {len(image)} bytes; kernel: {len(kernel)} bytes; SHA-256: {digest}")
