"""Prove native PS/2 keyboard and clicking the rendered calculator keypad work."""
from base64 import b64decode
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from pathlib import Path
from threading import Thread
from io import BytesIO
from PIL import Image,ImageChops
from playwright.sync_api import sync_playwright,expect
import os
class Quiet(SimpleHTTPRequestHandler):
    def log_message(self,*a):pass
out=Path('build/calculator-evidence')
out.mkdir(exist_ok=True)
with ThreadingHTTPServer(('127.0.0.1',0),Quiet) as server:
    Thread(target=server.serve_forever,daemon=True).start()
    with sync_playwright() as p:
        b=p.chromium.launch(executable_path=os.environ['CHROMIUM_EXECUTABLE'],args=['--no-sandbox'])
        page=b.new_page()
        page.goto(f'http://127.0.0.1:{server.server_port}/qa-emulator/harness.html')
        log=page.locator('#serial')
        expect(log).to_contain_text('Nova OS native desktop ready',timeout=18000)
        expect(log).to_contain_text('desktop: mouse ready')
        def key(scan):
            page.evaluate('(v)=>window.nova.keyboard_send_scancodes(v)',[scan,scan|128])
            page.wait_for_timeout(85)
        def snap(name):
            txt=page.locator('#screen canvas').evaluate("c=>c.toDataURL().split(',')[1]")
            value=b64decode(txt)
            (out/(name+'.png')).write_bytes(value)
            return Image.open(BytesIO(value)).convert('RGB')
        key(66);expect(log).to_contain_text('desktop: calculator')
        initial=snap('empty')
        key(2);key(3)
        page.evaluate("window.nova.keyboard_send_scancodes([42,13,141,170])")
        key(4);key(28)
        expect(log).to_contain_text('calculator: 15')
        result=snap('addition')
        assert ImageChops.difference(initial.crop((124,148,601,187)),result.crop((124,148,601,187))).getbbox()
        key(46);key(10);key(53);key(11);key(28)
        expect(log).to_contain_text('calculator: DIVIDE BY ZERO')
        err=snap('divide-by-zero')
        assert ImageChops.difference(result.crop((124,148,601,187)),err.crop((124,148,601,187))).getbbox()
        pos=[400,300]
        def click(x,y):
            while pos!=[x,y]:
                dx=max(-62,min(62,x-pos[0]));dy=max(-62,min(62,y-pos[1]))
                page.evaluate("(v)=>window.nova.bus.send('mouse-delta',v)",[dx,-dy])
                pos[0]+=dx;pos[1]+=dy;page.wait_for_timeout(95)
            page.evaluate("window.nova.bus.send('mouse-click',[true,false,false])")
            page.wait_for_timeout(90)
            page.evaluate("window.nova.bus.send('mouse-click',[false,false,false])")
            page.wait_for_timeout(90)
        for idx in [12,1,11,10,14]:
            click(147+(idx%4)*124+50,231+(idx//4)*47+18)
        expect(log).to_contain_text('calculator: 5')
        snap('mouse-keypad')
        key(1);expect(log).to_contain_text('desktop: home')
        click(608,411)
        candidates=log.inner_text()
        assert candidates.count('desktop: calculator')==2
        snap('reopened')
        (out/'serial.txt').write_text(candidates)
        print('PASS: keyboard 12+3=15, divide-by-zero guard, and genuine PS/2 mouse keypad 8-3=5.')
        b.close()
