"""Exercise original editor and sketch using genuine emulated PS/2 input."""
from pathlib import Path
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from threading import Thread
from playwright.sync_api import sync_playwright, expect
from base64 import b64decode
from PIL import Image, ImageChops
import os
class Quiet(SimpleHTTPRequestHandler):
    def log_message(self,*args):pass
out=Path("build/workspace-evidence")
out.mkdir(exist_ok=True)
with ThreadingHTTPServer(("127.0.0.1",0),Quiet) as server:
    Thread(target=server.serve_forever,daemon=True).start()
    with sync_playwright() as p:
        b=p.chromium.launch(executable_path=os.environ["CHROMIUM_EXECUTABLE"],headless=True)
        page=b.new_page()
        page.goto(f"http://127.0.0.1:{server.server_port}/qa-emulator/harness.html")
        log=page.locator("#serial")
        expect(log).to_contain_text("Nova OS native desktop ready",timeout=18000)
        expect(log).to_contain_text("desktop: mouse ready")
        def send(*scan):
            page.evaluate("(v)=>window.nova.keyboard_send_scancodes(v)",list(scan))
            page.wait_for_timeout(80)
        def key(code):
            send(code,code|128)
        def snap(name):
            page.wait_for_timeout(125)
            enc=page.locator("#screen canvas").evaluate("c=>c.toDataURL().split(',')[1]")
            path=out/(name+".png")
            path.write_bytes(b64decode(enc))
            return Image.open(path).convert("RGB")
        def move(dx,dy,n=1):
            for _ in range(n):
                page.evaluate("v=>window.nova.bus.send('mouse-delta',v)",[dx,-dy])
                page.wait_for_timeout(100)
        def button(down):
            page.evaluate("v=>window.nova.bus.send('mouse-click',[v,false,false])",down)
            page.wait_for_timeout(110)
        key(62)
        expect(log).to_contain_text("desktop: editor")
        empty=snap("editor-empty")
        for k in (49,24,47,30):
            key(k)
        # Make a visible change before reverting a real RAM snapshot.
        key(64)
        expect(log).to_contain_text("editor: memory copy kept")
        edited=snap("editor")
        send(224,75,224,203)
        key(45)
        changed=snap("editor-changed")
        key(65)
        expect(log).to_contain_text("editor: memory copy restored")
        restored=snap("editor-restored")
        roi=(100,204,290,235)
        assert ImageChops.difference(empty.crop(roi),edited.crop(roi)).getbbox()
        assert ImageChops.difference(edited.crop(roi),changed.crop(roi)).getbbox()
        assert not ImageChops.difference(edited.crop(roi),restored.crop(roi)).getbbox()
        key(63)
        expect(log).to_contain_text("desktop: sketch")
        blank=snap("sketch-empty")
        button(True)
        move(20,7,6)
        button(False)
        expect(log).to_contain_text("sketch: stroke started")
        drawing=snap("sketch")
        assert drawing.getpixel((460,321))!=blank.getpixel((460,321))
        key(1)
        key(63)
        retained=snap("sketch-retained")
        assert retained.getpixel((460,321))==drawing.getpixel((460,321))
        move(-53,4,6)
        button(True);button(False)
        assert "sketch: cleared" not in log.inner_text()
        button(True);button(False)
        expect(log).to_contain_text("sketch: cleared")
        cleared=snap("sketch-cleared")
        assert cleared.getpixel((460,321))==blank.getpixel((460,321))
        key(62)
        reopened=snap("editor-reopened")
        assert not ImageChops.difference(edited.crop(roi),reopened.crop(roi)).getbbox()
        (out/"serial.txt").write_text(log.inner_text())
        print("Native editor typed, edited, snapshotted/restored and persisted within the session; actual mouse sketch drawn, retained, confirmed before clear; no disk writes.")
