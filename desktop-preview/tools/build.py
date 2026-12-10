"""Build only repo-local NovaOS artifacts; never writes a physical disk."""
from pathlib import Path
from subprocess import run
import hashlib
import zlib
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
for unit in ("desktop","raster"):
    cmd("gcc",*flags,"-fno-builtin","-fno-asynchronous-unwind-tables","-march=i386","-Wall","-Wextra","-Werror","-Os","-c",f"src/{unit}.c","-o",f"build/{unit}.o")
cmd("ld","-m","elf_i386","-T","src/kernel.ld","-o","build/kernel.elf","build/entry.o","build/kernel.o","build/desktop.o","build/raster.o")
cmd("objcopy","-O","binary","build/kernel.elf","build/kernel.bin")
kernel=(build/"kernel.bin").read_bytes()
size=(len(kernel)+511)//512
if not 1<=size<=63:
    raise SystemExit("Kernel does not fit in the bounded boot transfer.")
cmd("gcc",*flags,f"-DKERNEL_SECTORS={size}","-c","src/boot.S","-o","build/boot.o")
cmd("ld","-m","elf_i386","-Ttext","0x7c00","--oformat","binary","-o","build/boot.bin","build/boot.o")
boot=(build/"boot.bin").read_bytes()
if len(boot)!=512 or boot[-2:]!=b"\x55\xaa":
    raise SystemExit("Invalid boot record.")
splash=zlib.decompress((root/"src/splash-vga.zlib").read_bytes())
if len(splash)!=768+320*200 or any(p>63 for p in splash[:768]):
    raise SystemExit("Invalid VGA artwork.")
image=boot+kernel+bytes(size*512-len(kernel))+splash.ljust(127*512,b"\0")
image=image.ljust(1_048_576,b"\0")
out=build/"novaos-i386-bios.img"
if out.is_symlink():
    raise SystemExit("Refusing a symlink output.")
out.write_bytes(image)
digest=hashlib.sha256(image).hexdigest()
print(f"NovaOS raw image: {len(image)} bytes; kernel: {len(kernel)} bytes; SHA-256: {digest}")
