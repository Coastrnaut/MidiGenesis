# Which stored MIDI files of the runs of record hold a copyright event (FF 02)? Counts only; every folder or file named holdout is left out.
import os,sys,collections
C=collections.Counter(); hit=[]
def meta2(b):
    # walk the tracks properly: FF 02 inside other data is not an event
    i=14; out=[]
    if b[:4]!=b"MThd": return None
    while i+8<=len(b):
        n=int.from_bytes(b[i+4:i+8],"big"); t=b[i+8:i+8+n]; ok=b[i:i+4]==b"MTrk"; i+=8+n
        if not ok: continue
        p=0; st=0
        def v(p):
            x=0
            while True:
                c=t[p]; p+=1; x=x<<7|c&127
                if c<128: return x,p
        try:
            while p<len(t):
                _,p=v(p); c=t[p]
                if c==0xFF: k=t[p+1]; n2,q=v(p+2); 
                if c==0xFF:
                    if k==2: out.append(t[q:q+n2])
                    p=q+n2
                elif c in(0xF0,0xF7): n2,q=v(p+1); p=q+n2
                else:
                    if c&128: st=c; p+=1
                    p+=1 if st>>4 in(12,13) else 2
        except IndexError: out.append(b"?broken")
    return out
for R in sys.argv[1:]:
    for b,ds,fs in os.walk(R):
        ds[:]=[d for d in ds if "holdout" not in d.lower() and "steer" not in d.lower() and d!=".git"]
        for f in fs:
            if "holdout" in f.lower() or not f.lower().endswith((".mid",".midi")): continue
            C[R]+=1; p=os.path.join(b,f)
            d=open(p,"rb").read()
            if b"\xff\x02" in d:
                m=meta2(d)
                if m: hit.append((os.path.relpath(p,R),m[:1]))
print(dict(C),"with a copyright event:",len(hit)); S=collections.Counter((h[0].split(os.sep)[0],h[1][0][:50]) for h in hit); print(*S.most_common(15),sep="\n")
