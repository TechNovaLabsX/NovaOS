"""Generate Nova OS's indexed VGA frame from its own artwork (Pillow, dev only)."""
from pathlib import Path
from PIL import Image, ImageOps
import zlib

root=Path(__file__).resolve().parents[1]
source=root/"web/nova-os-logo.webp"
art=Image.open(source).convert("RGB")
frame=Image.new("RGB",(320,200),(3,6,16))
art=ImageOps.contain(art,(320,200),Image.Resampling.LANCZOS)
frame.paste(art,((320-art.width)//2,(200-art.height)//2))
indexed=frame.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
old=indexed.getpalette()
palette=bytes(n >> 2 for n in old)[:768].ljust(768,b"\0")
(root/"src/splash-vga.zlib").write_bytes(zlib.compress(palette+indexed.tobytes(),9))
