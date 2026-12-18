# frames.py PID OUT: una línea por fotograma (t, ms, cargando) hasta perder el foco 4 s, cerrar el juego o 480 s
import sys,time,struct,json,subprocess,threading
pid,out=int(sys.argv[1]),sys.argv[2]; m=open(f'/proc/{pid}/mem','rb',buffering=0); stop=False; t0=time.monotonic()
def watch():
    global stop; n=0
    while not stop:
        c=json.loads(subprocess.run(['hyprctl','activewindow','-j'],capture_output=True,text=True).stdout or '{}').get('class')
        n=0 if c=='harry2.exe' else n+1
        if n>=4 or time.monotonic()-t0>480: stop=True
        time.sleep(1)
threading.Thread(target=watch,daemon=True).start()
def rd(a,n): m.seek(a); return m.read(n)
last=None; lt=0
with open(out,'w',buffering=1<<16) as o:
    try:
        while not stop:
            v=rd(0xf17fa4,8); t=time.monotonic()
            if v!=last:
                if last is not None: o.write(f'{t:.4f},{(t-lt)*1000:.2f},{rd(0xf150b4,4)!=bytes(4):d}\n')
                last=v; lt=t
            time.sleep(.0004)
    except OSError: pass
