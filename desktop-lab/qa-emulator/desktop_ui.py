"""Verify the native sidebar rows and window navigation."""
from http.server import SimpleHTTPRequestHandler,ThreadingHTTPServer
from threading import Thread
from pathlib import Path
from base64 import b64decode
from playwright.sync_api import sync_playwright,expect
import os
class Quiet(SimpleHTTPRequestHandler):
    def log_message(self,*_): pass
out=Path('build/plasma-evidence')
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
        def key(n):
            page.evaluate("n=>window.nova.keyboard_send_scancodes([n,n|128])",n)
            page.wait_for_timeout(120)
        capture('desktop')
        click(65,560)
        capture('launcher')
        click(720,560)
        expect(log).to_contain_text('theme: dark')
        capture('dark-launcher')
        key(67)
        expect(log).to_contain_text('theme: light')
        click(760,380)
        for i,name in enumerate(("files","terminal","settings","editor","sketch","calculator")):
            key(68)
            click(279+109*(i%4),259+99*(i//4))
            assert log.inner_text().rstrip().endswith('desktop: '+name)
            if i in (0,5):capture(name)
            click(595,560)
            assert log.inner_text().rstrip().endswith('desktop: home')
        click(56,73)
        assert log.inner_text().rstrip().endswith('desktop: files')
        click(186,560)
        assert log.inner_text().rstrip().endswith('desktop: terminal')
        click(65,560)
        click(412,119)
        for n in (46,30,38,46):key(n)
        key(28)
        assert log.inner_text().rstrip().endswith('desktop: calculator')
        click(595,560)
        assert log.inner_text().rstrip().endswith('desktop: home')
        print('PASS floating panel, desktop shortcuts, six app tiles, search, Show desktop, theme toggle')
        b.close()
