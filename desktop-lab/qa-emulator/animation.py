"""Check actual visible boot stages in the emulator before native desktop."""
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from threading import Thread
from playwright.sync_api import sync_playwright
import os
class Quiet(SimpleHTTPRequestHandler):
 def log_message(self,*_):pass
js="""window.stages=[];function observe(){
 const c=document.querySelector('#screen canvas');
 if(c?.width===320&&c.height===200){
  const ctx=c.getContext('2d');
  const count=(x,y,w,h,test)=>{
   const a=ctx.getImageData(x,y,w,h).data;
   let n=0;for(let i=0;i<a.length;i+=4)if(test(a[i],a[i+1],a[i+2]))n++;
   return n;
  };
  const white=(r,g,b)=>r>215&&g>215&&b>215;
  const bright=(r,g,b)=>r<140&&g>105&&b>160;
  const star=count(110,24,100,69,white),glints=count(110,24,100,69,bright);
  const left=count(49,101,91,40,white), right=count(210,101,67,40,white);
  const ring=[[159,167],[164,169],[166,173],[164,177],[159,179],[154,177],[152,173],[154,169]];
  const spin=ring.map(([x,y])=>count(x,y,2,2,(r,g,b)=>r<150&&g>165&&b>190)).join('');
  const next={star,glints,left,right,spin};
  if(JSON.stringify(next)!==JSON.stringify(window.stages.at(-1)))window.stages.push(next);
 }
 requestAnimationFrame(observe);
}requestAnimationFrame(observe);"""
with ThreadingHTTPServer(("127.0.0.1",0),Quiet) as s:
 Thread(target=s.serve_forever,daemon=True).start()
 with sync_playwright() as p:
  b=p.chromium.launch(executable_path=os.environ["CHROMIUM_EXECUTABLE"],headless=True)
  page=b.new_page();page.add_init_script(js)
  page.goto(f"http://127.0.0.1:{s.server_port}/qa-emulator/harness.html")
  page.wait_for_function("document.querySelector('#serial')?.textContent.includes('Nova OS native desktop ready')",timeout=18000)
  v=page.evaluate("window.stages")
  arc=next(i for i,x in enumerate(v) if x["glints"]>0 and x["star"]==0 and x["left"]==0)
  emblem=next(i for i,x in enumerate(v) if x["star"]>20 and x["left"]==0)
  title=next(i for i,x in enumerate(v) if x["left"]>150 and x["right"]<20)
  full=next(i for i,x in enumerate(v) if x["left"]>150 and x["right"]>200)
  ring={x["spin"] for x in v[full:] if "4" in x["spin"]}
  assert arc<emblem<title<full and len(ring)>=5, (arc,emblem,title,full,ring,v)
  print("Observed in native VGA order: orbit, emblem, partial then full title, "+str(len(ring))+" spinner positions, desktop.")
