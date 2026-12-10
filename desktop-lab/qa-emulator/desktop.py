"""Boot the native desktop and exercise actual virtual keyboard and VGA."""
from base64 import b64decode
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from pathlib import Path
from threading import Thread
from playwright.sync_api import sync_playwright,expect
from PIL import Image,ImageChops,ImageStat
from zlib import decompress
import os

class Quiet(SimpleHTTPRequestHandler):
    def log_message(self,*_):pass

def save(page,path):
    dat=page.locator("#screen canvas").evaluate("(c)=>c.toDataURL().split(',')[1]")
    path.write_bytes(b64decode(dat))

root=Path("build/gui-evidence")
root.mkdir(parents=True,exist_ok=True)
with ThreadingHTTPServer(("127.0.0.1",0),Quiet) as s:
    Thread(target=s.serve_forever,daemon=True).start()
    with sync_playwright() as p:
        b=p.chromium.launch(executable_path=os.environ["CHROMIUM_EXECUTABLE"],headless=True)
        page=b.new_page()
        page.goto(f"http://127.0.0.1:{s.server_port}/qa-emulator/harness.html")
        log=page.locator("#serial")
        first=page.wait_for_function("""()=>{
          const c=document.querySelector('#screen canvas');
          if(c?.width!==320||c.height!==200)return false;
          const d=c.getContext('2d').getImageData(260,101,14,39).data;
          let n=0;for(let i=0;i<d.length;i+=4)if(d[i]>215&&d[i+1]>215&&d[i+2]>215)n++;
          const q=c.getContext('2d').getImageData(140,183,40,5).data;
          let blue=0;for(let i=2;i<q.length;i+=4) if(q[i]>32)blue++;
          return n>100 && blue>30 ? c.toDataURL().split(',')[1] : false;
        }""",timeout=18000)
        (root/"boot.png").write_bytes(b64decode(first.json_value()))
        raw=decompress(Path("src/splash-vga.zlib").read_bytes())
        expected=Image.frombytes("P",(320,200),raw[768:]);expected.putpalette([x*255//63 for x in raw[:768]])
        assert max(ImageStat.Stat(ImageChops.difference(Image.open(root/"boot.png").convert("RGB"),expected.convert("RGB"))).mean)<3
        expect(log).to_contain_text("Nova OS native desktop ready",timeout=18000)
        page.wait_for_timeout(120)
        save(page,root/"desktop.png")
        def key(*make):
            codes=[*make,*([224] if make[0]==224 else []),make[-1]|128]
            page.evaluate("(codes)=>window.nova.keyboard_send_scancodes(codes)",codes)
            page.wait_for_timeout(90)
        key(59)
        expect(log).to_contain_text("desktop: files")
        key(224,80)
        key(28)
        expect(log).to_contain_text("file: HELP.TXT F1 FILES.")
        save(page,root/"files.png")
        key(14)
        key(4)
        key(28)
        expect(log).to_contain_text("file: RELEASE.TXT")
        key(60)
        expect(log).to_contain_text("desktop: terminal")
        key(38);key(31);key(28)
        expect(log).to_contain_text("terminal: WELCOME.TXT HELP.TXT RELEASE.TXT")
        save(page,root/"terminal.png")
        key(35);key(18);key(38);key(25);key(28)
        expect(log).to_contain_text("terminal: HELP LS INFO CLEAR")
        key(61)
        expect(log).to_contain_text("desktop: settings")
        save(page,root/"settings-before.png")
        key(3)
        expect(log).to_contain_text("accent: violet")
        save(page,root/"settings.png")
        a=Image.open(root/"settings-before.png").convert("RGB")
        c=Image.open(root/"settings.png").convert("RGB")
        assert ImageChops.difference(a,c).getbbox() is not None
        key(1)
        expect(log).to_contain_text("desktop: home")
        save(page,root/"home-accent.png")
        for name in ("boot","desktop","files","terminal","settings","home-accent"):
            im=Image.open(root/f"{name}.png")
            print(name,im.size)
            assert im.size==((320,200) if name=="boot" or "VBE 800x600 ready" not in log.inner_text() else (800,600))
        (root/"serial.txt").write_text(log.inner_text())
        b.close()
print("Native VGA boot, desktop, keyboard focus, readable image-backed Files, Terminal, Settings accent, and return home passed.")
