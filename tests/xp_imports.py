# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
# Checks that a program calls only functions that Windows XP has.  python3 tests/xp_imports.py PROGRAM.exe FOLDER_WITH_REACTOS_SPEC_FILES
import re,sys,subprocess,os
dump=subprocess.run(['i686-w64-mingw32-objdump','-p',sys.argv[1]],capture_output=True,text=True,errors='replace').stdout
bad=n=0; dll=None
for l in dump.splitlines():
    m=re.search(r'DLL Name: (\S+)',l)
    if m:
        dll=m[1].lower().replace('.dll',''); p=os.path.join(sys.argv[2],dll+'.spec'); spec=open(p,errors='replace').read() if os.path.exists(p) else None
        if spec is None: print('NO XP LIST FOR',dll); bad+=1
        continue
    m=re.match(r'^\t[0-9a-f]+\s+\S+\s+([A-Za-z_?]\w*)$',l)
    if not(dll and spec and m): continue
    n+=1; ok=False; seen=[]
    for d in spec.splitlines():
        d=d.split('#')[0]; k=re.match(r'^\s*(?:@|\d+)\s+\w+\s+((?:-\S+\s+)*)'+re.escape(m[1])+r'(?:\(|\s|$)',d)
        if not k: continue
        seen.append(d.strip()); v=re.search(r'-version=(\S+)',k[1])
        if ' stub' in d.split('(')[0]: continue
        if not v: ok=True; continue
        for r in v[1].split(','):                    # XP is 5.1 = 0x501
            a,_,b=r.partition('-'); lo=int(a.rstrip('+'),16); hi=0xfff if r.endswith('+') else int(b,16) if b else lo; ok|=lo<=0x501<=hi
    if not ok: bad+=1; print('NOT IN XP:',dll,m[1],seen)
print(n,'functions checked,',bad,'not in XP'); sys.exit(bad!=0 or n<100)
