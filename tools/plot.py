# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
# python3 tools/plot.py : draws docs/comparison.png from docs/sweep_results.txt
import collections,matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
d=collections.defaultdict(list)
for l in open('docs/sweep_results.txt'):
    p=l.split(); 
    if p[1]=='avg': d[p[0],float(p[2])].append(float(p[4]))
fig,ax=plt.subplots(figsize=(9,5.4),dpi=170); ax.set_facecolor('#fff')
for ch,n,c in(('0','Stork, steady noise','#257de0'),('2','Stork, Moderate fading','#00b894'),('3','Stork, Poor fading','#f2a600')):
    x=sorted(s for k,s in d if k==ch); y=[sum(d[ch,s])/len(d[ch,s]) for s in x]; ax.plot(x,y,color=c,lw=2,label=n+' (simulated)'); ax.annotate(n.split(', ')[1],(x[-1],y[-1]),xytext=(6,-3),textcoords='offset points',fontsize=9,color='#444')
V=[(15.75,5629,'',0,0),(16.25,5802,'',0,0),(17.25,8489,'2750 Hz version (likely)',-8,8),(30,5920,'Winlink test, 2020',4,-17)]
ax.plot([v[0] for v in V],[v[1] for v in V],'o',ms=9,color='#f47230',mec='#fff',mew=1.5,label='VARA HF, steady noise (published)',zorder=5)
for x,y,t,dx,dy in V: ax.annotate(t,(x,y),xytext=(dx,dy),textcoords='offset points',ha='right',fontsize=8.5,color='#444')
ax.set_xlim(-14.5,37); ax.set_ylim(0,10500); ax.set_xticks(range(-10,31,5)); ax.set_xlabel('SNR in 3 kHz, dB (equal average power)',color='#444'); ax.set_ylabel('User data, bit/s, uncompressed',color='#444')
ax.set_title('Stork (simulated) against VARA HF published figures',loc='left',fontsize=12,color='#111'); ax.grid(axis='y',color='#e6e6e6',lw=.8); ax.set_axisbelow(True)
for s in('top','right','left'): ax.spines[s].set_visible(False)
ax.tick_params(length=0,colors='#555'); ax.legend(frameon=False,loc='upper left',fontsize=9); fig.tight_layout(); fig.savefig('docs/comparison.png')
