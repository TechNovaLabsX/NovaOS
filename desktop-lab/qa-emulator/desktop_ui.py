"""Verify the new native workspace layout and clickable shortcut cards."""
from http.server import SimpleHTTPRequestHandler,ThreadingHTTPServer
from threading import Thread
from pathlib import Path
from base64 import b64decode
from playwright.sync_api import sync_playwright,expect
import os
class Quiet(SimpleHTTPRequestHandler):
    def log_message(self,*_): pass
out=Path('build/redesign-evidence')
out.mkdir(exist_ok=True)
with ThreadingHTTPServer(('127.0.0.1',0),Quiet) as h:
    Thread(target=h.serve_forever,daemon=True).start()
    with sync_playwright() as p:
        b=p.chromium.launch(executable_path=os.environ['CHROMIUM_EXECUTABLE'],args=['--no-sandbox'])
        page=b.new_page()
        page.goto(f'http://127.0.0.1:{h.server_port}/qa-emulator/harness.html')
        log=page.locator('#serial')
        expect(log).to_contain_text('Nova OS native desktop ready',timeout=18000)
        expect(log).to_contain_text('desktop: mouse ready')
        pos=[400,300]
        def click(x,y):
            while tuple(pos)!=(x,y):
                dx=max(-62,min(62,x-pos[0]));dy=max(-62,min(62,y-pos[1]))
                page.evaluate("(v)=>window.nova.bus.send('mouse-delta',v)",[dx,-dy])
                pos[0]+=dx;pos[1]+=dy
                page.wait_for_timeout(95)
            page.evaluate("window.nova.bus.send('mouse-click',[true,false,false])")
            page.wait_for_timeout(100)
            page.evaluate("window.nova.bus.send('mouse-click',[false,false,false])")
            page.wait_for_timeout(100)
        canvas=page.locator('#screen canvas')
        def capture(name):
            (out/(name+'.png')).write_bytes(b64decode(canvas.evaluate("c=>c.toDataURL().split(',')[1]")))
        assert canvas.evaluate('c=>c.width===800 && c.height===600')
        capture('desktop')
        click(605,190);expect(log).to_contain_text('desktop: files');capture('files')
        click(675,100);expect(log).to_contain_text('desktop: home')
        click(604,249);expect(log).to_contain_text('desktop: terminal');capture('terminal')
        click(675,100)
        click(606,359);expect(log).to_contain_text('desktop: calculator');capture('calculator')
        print('PASS new shortcut cards, Files, Terminal, Calculator, and window back action through the virtual mouse')
        b.close()
