from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from threading import Thread
from playwright.sync_api import sync_playwright, expect
import os,pathlib
from PIL import Image, ImageChops, ImageStat
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*_):pass
with ThreadingHTTPServer(('127.0.0.1',0),Quiet) as s:
 Thread(target=s.serve_forever,daemon=True).start()
 with sync_playwright() as p:
  browser=p.chromium.launch(executable_path=os.environ['CHROMIUM_EXECUTABLE'],headless=True)
  page=browser.new_page(viewport={'width':1020,'height':900})
  page.on('pageerror',lambda e:print('PAGEERROR',e,flush=True))
  page.goto(f'http://127.0.0.1:{s.server_port}/qa-emulator/harness.html')
  # Capture the emulated VGA canvas, not an HTML illustration.
  path=pathlib.Path('docs/emulator-boot-splash.png')
  frame=page.wait_for_function("""() => {
    const canvas = document.querySelector('#screen canvas');
    if (!(canvas?.width === 320 && canvas?.height === 200)) return false;
    const ctx = canvas.getContext('2d');
    const center = ctx.getImageData(50,28,220,135).data;
    let bright=0;
    for(let i=0;i<center.length;i+=4) if(center[i]>215&&center[i+1]>215&&center[i+2]>215) bright++;
    return bright>500 ? canvas.toDataURL('image/png').split(',')[1] : false;
  }""",timeout=18000)
  import base64
  path.write_bytes(base64.b64decode(frame.json_value()))
  from zlib import decompress
  raw=decompress(pathlib.Path('src/splash-vga.zlib').read_bytes())
  indexed=Image.frombytes('P',(320,200),raw[768:])
  indexed.putpalette([x*255//63 for x in raw[:768]])
  expected=indexed.convert('RGB')
  actual=Image.open(path).convert('RGB')
  err=ImageStat.Stat(ImageChops.difference(expected,actual)).mean
  assert max(err)<3, err
  print('Real VGA splash matched the packed logo frame:',err,flush=True)
  expect(page.locator('#serial')).to_contain_text('No filesystem support in this milestone.',timeout=26000)
  log=page.locator('#serial').inner_text()
  assert 'Developed by E Hemanathan' in log and 'Nova OS 32-bit' in log and 'help  info  files  clear' in log
  print(log,flush=True)
  pathlib.Path('build/serial-test.txt').write_text(log+'\n')
  page.screenshot(path='docs/emulator-console.png')
  browser.close()
