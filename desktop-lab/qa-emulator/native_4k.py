"""Verify native framebuffer dimensions and actual PS/2 keyboard/mouse in QEMU."""
from pathlib import Path
from PIL import Image,ImageChops
import hashlib,json,os,subprocess,tempfile,time
ROOT=Path(__file__).resolve().parents[1]
DISK=ROOT/'build/novaos-i386-bios.img'
OUT=ROOT/'build/native-4k-evidence'
OUT.mkdir(exist_ok=True)
qemu=os.environ['NOVA_QEMU']
rom=Path(os.environ['NOVA_SEABIOS'])
share=os.environ['NOVA_QEMU_SHARE']
before=hashlib.sha256(DISK.read_bytes()).digest()

def run(vram,expected):
    log=OUT/f'serial-{vram}.txt'
    with tempfile.TemporaryDirectory(prefix='nova-qmp-') as td:
        err=OUT/f'qemu-{vram}.txt'
        with err.open('w') as e:
            proc=subprocess.Popen([qemu,'-L',share,'-nodefaults','-machine','pc,accel=tcg','-m','128','-display','none','-no-reboot',
                '-bios',str(rom/'bios-256k.bin'),'-device',f'VGA,vgamem_mb={vram},romfile='+str(rom/'vgabios-stdvga.bin'),
                '-drive',f'file={DISK},format=raw,if=ide,snapshot=on','-serial',f'file:{log}','-monitor','none','-qmp','stdio','-nic','none'],stderr=e,stdin=subprocess.PIPE,stdout=subprocess.PIPE)
            try:
                json.loads(proc.stdout.readline())
                def qmp(name,**args):
                    proc.stdin.write(json.dumps({'execute':name,'arguments':args}).encode()+b'\n')
                    proc.stdin.flush()
                    while True:
                        reply=proc.stdout.readline()
                        if not reply:raise RuntimeError(err.read_text())
                        x=json.loads(reply)
                        if 'error' in x:raise RuntimeError(x)
                        if 'return' in x:return x['return']
                qmp('qmp_capabilities')
                def serial(text):
                    for _ in range(200):
                        if log.exists() and text in log.read_text():return
                        if proc.poll() is not None:break
                        time.sleep(.05)
                    raise AssertionError((text,log.read_text() if log.exists() else err.read_text()))
                def capture(name):
                    ppm=Path(td)/(name+'.ppm')
                    qmp('screendump',filename=str(ppm))
                    im=Image.open(ppm).convert('RGB')
                    assert im.size==expected,(name,im.size,expected)
                    im.save(OUT/(name+'.png'))
                    return im
                def hmp(cmd):
                    ans=qmp('human-monitor-command',**{'command-line':cmd})
                    assert not ans or not any(s in ans.lower() for s in ['unknown command','invalid parameter','error']),ans
                def key(key):
                    hmp('sendkey '+key+' 45');time.sleep(.14)
                serial('Nova OS native desktop ready')
                serial(f'Nova OS VBE {expected[0]}x{expected[1]} ready')
                if vram==16:
                    capture('fallback-800x600')
                    key('f1');serial('desktop: files')
                    print('PASS 16 MiB VGA: native 800×600 fallback and Files.')
                    return
                begin=capture('Nova-OS-4K-Launcher')
                key('f10')
                capture('Nova-OS-4K-Desktop')
                key('f1');serial('desktop: files');key('ret');serial('file: WELCOME.TXT')
                capture('Nova-OS-4K-Files')
                key('f2');serial('desktop: terminal')
                for c in ['h','e','l','p','ret']:key(c)
                serial('terminal: HELP LS INFO CLEAR')
                key('f8');serial('desktop: calculator')
                for c in ['8','minus','3','ret']:key(c)
                serial('calculator: 5')
                capture('Nova-OS-4K-Calculator')
                key('esc');serial('desktop: home')
                # Real PS/2 relative motion from native cursor (400,300) to the Apps button.
                for _ in range(6):
                    hmp('mouse_move -56 43');time.sleep(.07)
                hmp('mouse_button 1');time.sleep(.12);hmp('mouse_button 0');time.sleep(.15)
                mouse=capture('Nova-OS-4K-Mouse-Opened')
                roi=(980,340,1260,500)
                assert not ImageChops.difference(begin.crop(roi),mouse.crop(roi)).getbbox()
                key('f9');serial('theme: light')
                light=capture('Nova-OS-4K-Light')
                assert ImageChops.difference(begin.crop(roi),light.crop(roi)).getbbox()
                print('PASS 64 MiB VGA: six true 3840×2160 captures, keyboard Apps/Files/Terminal/Calculator, PS/2 mouse and theme switch.')
            finally:
                proc.terminate()
                try:proc.wait(timeout=4)
                except subprocess.TimeoutExpired:proc.kill();proc.wait()
run(64,(3840,2160))
run(16,(800,600))
assert hashlib.sha256(DISK.read_bytes()).digest()==before
