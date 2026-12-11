"""Verify clicking through virtual PS/2 device events, not shell hotkeys."""
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from threading import Thread
from pathlib import Path
from playwright.sync_api import sync_playwright, expect
from base64 import b64decode
import os
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*_):pass
with ThreadingHTTPServer(("127.0.0.1",0),Quiet) as server:
 Thread(target=server.serve_forever,daemon=True).start()
 with sync_playwright() as p:
  b=p.chromium.launch(executable_path=os.environ["CHROMIUM_EXECUTABLE"],headless=True)
  page=b.new_page()
  page.goto(f"http://127.0.0.1:{server.server_port}/qa-emulator/harness.html")
  log=page.locator("#serial")
  expect(log).to_contain_text("desktop: mouse ready",timeout=12000)
  expect(log).to_contain_text("Nova OS native desktop ready")
  page.evaluate("window.nova.keyboard_send_scancodes([1,129])")
  page.wait_for_timeout(150)
  for _ in range(6):
   page.evaluate("window.nova.bus.send('mouse-delta',[-57,38])")
   page.wait_for_timeout(150)
  page.evaluate("window.nova.bus.send('mouse-click',[true,false,false])")
  page.wait_for_timeout(150)
  page.evaluate("window.nova.bus.send('mouse-click',[false,false,false])")
  expect(log).to_contain_text("desktop: files",timeout=5000)
  for _ in range(6):
   page.evaluate("window.nova.bus.send('mouse-delta',[52,-28])")
   page.wait_for_timeout(150)
  page.evaluate("window.nova.bus.send('mouse-click',[true,false,false])")
  page.wait_for_timeout(150)
  page.evaluate("window.nova.bus.send('mouse-click',[false,false,false])")
  expect(log).to_contain_text("file: WELCOME.TXT",timeout=5000)
  canvas=page.locator("#screen canvas").evaluate("(c)=>c.toDataURL().split(',')[1]")
  Path("build/gui-mouse-files.png").write_bytes(b64decode(canvas))
  print(log.inner_text())
  b.close()
