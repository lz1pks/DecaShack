# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
#!/usr/bin/env python3
# Makes data/map.z from countries-110m.json and countries-50m.json of the npm package world-atlas 2 (Natural Earth 4.1, public domain).
# Format, 16-bit little endian: for each of two levels: number of polygons; per polygon number of rings; per ring number of points and x,y in 1/100 degree;
# then number of border lines, each with number of points and x,y.
import collections,json,struct,sys,zlib
out=b''
for f in sys.argv[1:3]:
    d=json.load(open(f)); sx,sy=d['transform']['scale']; tx,ty=d['transform']['translate']; arcs=[]
    for a in d['arcs']:
        x=y=0; p=[]
        for dx,dy in a: x+=dx; y+=dy; p.append((round((x*sx+tx)*100),round((y*sy+ty)*100)))
        arcs.append(p)
    def line(ix,ring=False):
        r=[]
        for i in ix: a=arcs[i] if i>=0 else arcs[~i][::-1]; r+=a[1:] if r else a
        # shapes that cross 180 degrees go on beyond it (up to 327 degrees fit); the program draws the map repeated every 360
        o=[]; w=0
        for k,(x,y) in enumerate(r):
            if k: w+=36000 if x-r[k-1][0]<-18000 else -36000 if x-r[k-1][0]>18000 else 0
            if not o or o[-1]!=(x+w,y): o.append((x+w,y))
        if ring and w: o+=[(o[-1][0],-9000),(o[0][0],-9000),o[0]] # Antarctica goes round the pole
        m=min(x for x,_ in o)+max(x for x,_ in o); s=-36000 if m>36000 else 36000 if m<-36000 else 0
        return [(x+s,y) for x,y in o]
    put=lambda p: struct.pack('<H',len(p))+b''.join(struct.pack('<hh',*q) for q in p)
    g=lambda o:[o] if 'arcs' in o else [z for y in o['geometries'] for z in g(y)]
    polys=[p for o in g(d['objects']['land']) for p in (o['arcs'] if o['type']=='MultiPolygon' else [o['arcs']])]; out+=struct.pack('<H',len(polys))
    for p in polys: rs=[line(r,True) for r in p]; out+=struct.pack('<H',len(rs))+b''.join(map(put,rs))
    use=collections.defaultdict(set)
    for n,o in enumerate(g(d['objects']['countries'])):
        for p in (o['arcs'] if o['type']=='MultiPolygon' else [o['arcs']]):
            for r in p:
                for i in r: use[i if i>=0 else ~i].add(n)
    b=[line([i]) for i,s in sorted(use.items()) if len(s)>1]; out+=struct.pack('<H',len(b))+b''.join(map(put,b))
    print(f,len(polys),'polygons',len(b),'borders')
z=zlib.compress(out,9); open(sys.argv[3],'wb').write(z); print(len(out),'->',len(z),'bytes')
