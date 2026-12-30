# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#!/usr/bin/env python3
# SNR at which 50 % and 90 % of the Stork blocks (or headers) decode, by simulation. Writes docs/threshold_results.txt.
#   make build/native/phy_sim ; python3 tools/thresholds.py [frames per batch, default 100]
# Every batch has its own random data, noise, fading and tuning error. All SNR here are average signal power over noise in 2500 Hz.
import math,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
N=int(sys.argv[1]) if len(sys.argv)>1 else 100; BATCH=3; REF=10*math.log10(3000/2500) # phy_sim counts noise in 3 kHz
GUESS=[-13,-12,-10,-7,-5,-2,1,3,5,6,10,13,16,18,20,22]
def rate(ch,lv,snr,n,seed,hdr):
    o=subprocess.run(['nice','-n','5','build/native/phy_sim',str(ch),str(lv),repr(snr-REF),str(n),'1' if hdr else '0',str(seed)],capture_output=True,text=True,check=True).stdout
    return int(re.search(r'hdr +(\d+)',o)[1])/n if hdr else eval(re.search(r'slots +(\d+/\d+)',o)[1])
def search(job):
    ch,lv,seed,hdr=job; p={}; step,fine=(1,.25) if ch==0 else (3,.75); n=N if ch or hdr else N if lv<3 else max(20,N*2//5)
    def f(x):
        if x not in p: p[x]=rate(ch,4 if hdr else lv,x,n,seed,hdr)
        return p[x]
    x=float(-12 if hdr else GUESS[lv]); lo=x
    while f(lo)>=.5: lo-=step
    hi=max(x,lo+step)
    while f(hi)<.9 and hi<60: hi+=step
    out=[]
    for want in (.5,.9):
        s=sorted(p); b=next((q for q in s if p[q]>=want),None)
        if b is None: out.append(float('nan')); continue
        a=max(q for q in s if q<b)
        while b-a>fine+1e-9:
            m=(a+b)/2
            if f(m)>=want: b=m
            else: a=m
        out.append(a+(b-a)*(want-p[a])/(p[b]-p[a]))
    return job,n,out,sorted(p.items())
jobs=[(ch,0,s,True) for ch in range(4) for s in range(1,BATCH+1)]+[(ch,lv,s,False) for ch in range(4) for lv in range(16) for s in range(1,BATCH+1)]
R={}; NF={}
with open('docs/threshold_results.txt','w') as F:
    F.write('Stork decoding thresholds, simulated with tools/thresholds.py. SNR in dB, average signal power over noise in 2500 Hz.\nChannels: 0 steady noise, 1 good (0.5 ms, 0.1 Hz), 2 moderate (1 ms, 0.5 Hz), 3 poor (2 ms, 1 Hz). One transmission, no repeats. nan = never reached at any SNR tried (up to about 60 dB).\n\nRaw: channel level batch frames : SNR=share decoded ...\n')
    with ThreadPoolExecutor(4) as E:
        for (ch,lv,s,h),n,o,p in E.map(search,jobs):
            R.setdefault((ch,'hdr' if h else lv),[]).append(o); NF[ch,'hdr' if h else lv]=n*BATCH; F.write(f"{ch} {'hdr' if h else lv} {s} {n} : "+' '.join(f'{a:.2f}={b:.3f}' for a,b in p)+'\n'); F.flush()
    F.write('\nMean of the batches (lowest .. highest batch)\nchannel level frames/point   50 %                      90 %\n')
    for k,v in R.items():
        c=[f"{sum(q)/len(q):6.1f} ({min(q):.1f} .. {max(q):.1f})" for q in zip(*v)]; F.write(f'{k[0]:>4} {k[1]:>6} {NF[k]:>8}      {c[0]:<25} {c[1]}\n')
