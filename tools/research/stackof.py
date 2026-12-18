# stackof.py PID TID: rango de la pila Windows de un hilo
import struct,sys,re,subprocess,time,os
pid,tid=sys.argv[1:3]; here=os.path.dirname(os.path.abspath(__file__)); mem=open(f'/proc/{pid}/mem','rb',buffering=0)
tebs=subprocess.run(['python3',here+'/find_tebs.py',pid],capture_output=True,text=True).stdout
rng=[tuple(int(x,16) for x in m) for m in re.findall(r'stack=(0x[0-9a-f]+)-(0x[0-9a-f]+)',tebs)]; rng=[r for r in rng if r[0]]
best={}
for _ in range(1500):
    sc=open(f'/proc/{pid}/task/{tid}/syscall').read().split()
    if sc[0]!='running':
        sp=int(sc[-2],16)
        try: mem.seek(sp); u=mem.read(0x4000)
        except OSError: u=b''
        for w in [sp]*50+[w for (w,) in struct.iter_unpack('<I',u[:len(u)//4*4])]:
            for r in rng:
                if r[0]<=w<r[1]: best[r]=best.get(r,0)+1
    if sum(best.values())>3000: break
    time.sleep(.002)
if not best: sys.exit('sin pila')
r=max(best,key=best.get); print(f'{r[0]:#x} {r[1]:#x}')
