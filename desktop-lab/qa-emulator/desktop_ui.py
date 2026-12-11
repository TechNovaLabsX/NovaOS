"""Verify the native sidebar rows and window navigation."""
from http.server import SimpleHTTPRequestHandler,ThreadingHTTPServer
from threading import Thread
from pathlib import Path
from base64 import b64decode
from playwright.sync_api import sync_playwright,expect
import os
class Quiet(SimpleHTTPRequestHandler):
    def log_message(self,*_): pass
out=Path('build/aurora-evidence')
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
        capture('dark-launcher')
        click(720,17)
        expect(log).to_contain_text('theme: light')
        capture('light-launcher')
        key(67)
        expect(log).to_contain_text('theme: dark')
        for i,name in enumerate(("files","terminal","settings","editor","sketch","calculator")):
            click(279+109*(i%4),259+99*(i//4))
            assert log.inner_text().rstrip().endswith('desktop: '+name)
            if i in (0,5):capture(name)
            click(725,100)
            assert log.inner_text().rstrip().endswith('desktop: home')
        click(130,310)
        assert log.inner_text().rstrip().endswith('desktop: calculator')
        click(223,556)
        assert log.inner_text().rstrip().endswith('desktop: home')
        click(412,119)
        for n in (20,18,19,50):key(n)
        capture('search')
        key(28)
        assert log.inner_text().rstrip().endswith('desktop: terminal')
        click(279,556)
        assert log.inner_text().rstrip().endswith('desktop: files')
        key(1)
        key(15)
        key(44);key(44);key(44)
        before=log.inner_text()
        key(28)
        assert before==log.inner_text()
        key(1)
        print('PASS native launcher, 6 app tiles, recent app, search results and no-match, dock, and light/dark switching')
        b.close()
