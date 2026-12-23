"""How often could silent cases 1 to 4 occur in the real songs? Reads the chart text only (no program). Works on plain rules of docs/mgl/chart.md:
PAT name LANE bars / PAT b = a; SECTION "x" bars=n; uses "place pattern [options], ..."; LAYER to from src [in ...]."""
import os,re,sys,collections
PC=dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)
def parse(t):
    pats,secs,layers,cur,sec={},[],[],None,None
    for n,l in enumerate(t.replace("\r","").split("\n"),1):
        l=l.strip(); w=l.split()
        if not w or l[0]=="#" or l.startswith("```"): continue
        if l.upper()=="END OF SONG": break
        if w[0]=="PAT":
            sec=None
            if len(w)>3 and w[2]=="=" and w[3] in pats: b=pats[w[3]]; cur=pats[w[1]]=dict(lane=b["lane"],bars=0,ctl=[],pit=list(b["pit"]),base=b,bar=0)
            else: cur=pats[w[1]]=dict(lane=w[2] if len(w)>2 else "?",bars=0,ctl=[],pit=[],base=None,bar=0)
        elif w[0]=="SECTION":
            cur=None; m=re.search(r"bars=(\d+)",l); nm=re.search(r'"([^"]*)"',l); sec=dict(name=nm.group(1) if nm else w[1],bars=int(m.group(1)) if m else 0,uses=[]); secs.append(sec)
        elif w[0]=="LAYER" and len(w)>3:
            m=re.search(r"\bin (.+)$",l); names=None if not m or m.group(1).strip()=="all" else re.findall(r'"([^"]*)"',m.group(1)) or m.group(1).split(); layers.append((n,l,w[1],w[3],names))
        elif cur is not None:
            if w[0]=="BAR" and len(w)>1 and w[1].isdigit(): cur["bar"]=int(w[1])-1
            elif w[0] in("BEND","DIP","SWELL","CC"): cur["ctl"].append((n,l))
            else: cur["pit"]+= [12*(int(o)+1)+PC[a]+(1 if s=="#" else -1 if s=="b" else 0) for a,s,o in re.findall(r"\b([A-G])([#b]?)(-?\d)\b",l)]
        elif sec is not None and re.match(r"[\d:,\-]+$",w[0].rstrip(",")) and len(w)>1 and w[1]!="mute" and w[2:3]!=["from"]:
            for part in l[len(w[0]):].split(","):
                p=part.split()
                if p and p[0] in pats: sec["uses"].append((n,w[0],p[0],p[1:]))
    return pats,secs,layers
def look(t):
    P,S,Y=parse(t); out=[]
    for n,l in ((n,l) for p in P.values() for n,l in p["ctl"]):
        if l.startswith("BEND"):
            v=[float(x) for x in re.findall(r"[+-]?\d+(?:\.\d+)?",l.split(None,2)[2])] if len(l.split())>3 else []
            if any(abs(x)>2 for x in v[:2]): out.append(("bend over two half steps",n,l))
    used={u[2] for s in S for u in s["uses"]}
    for name,p in P.items():
        if p["ctl"] and name not in used and not any(q["base"] is p and k in used for k,q in P.items()): out.append(("control in a pattern that is never placed",p["ctl"][0][0],name))
    for s in S:
        lanes={P[u[2]]["lane"] for u in s["uses"]}
        for n,l,to,src,names in Y:
            if (names is None or s["name"] in names) and to in lanes: out.append(("layer skipped, its lane plays",n,f'{l} | section {s["name"]}'+(" (named)" if names else " (all)")))
        for n,_,name,o in s["uses"]:
            up=next((int(float(x[3:].lstrip("+"))) for x in o if re.match(r"up=[+-]?\d",x)),0); pit=P[name]["pit"]
            if up and pit and (min(pit)+up<0 or max(pit)+up>127): out.append(("note moved out of range",n,f"{name} up={up}"))
    return out,len(Y),sum(len(s["uses"]) for s in S)
if __name__=="__main__":
    T='''SONG "x"\nLAYER SAX from TPT up=-12 in "A"\nPAT t TPT 1\nM C4 4\nBEND 1 0 > -3 2\nPAT s SAX 1\nM C4 4\nPAT z EP 1\nM G9 4\nBEND 1 0 > 1 2\nSECTION "A" bars=2\n1-2 t, s\nSECTION "B" bars=2\n1-2 t up=60\nEND OF SONG\n'''
    print("planted:",[x[0] for x in look(T)[0]]); T2=T.replace("-3 2","-2 2").replace("1-2 t, s","1-2 t").replace("up=60","up=12").replace("1-2 t up=12","1-2 t up=12, z, s"); print("clean:",look(T2)[0])
    T3=T2.replace("1-2 t up=12, z, s","1-2 z up=12, s"); print("range:",[x[0] for x in look(T3)[0]])
    N=collections.Counter(); K=collections.Counter(); ex=collections.defaultdict(list); uses=0; big=0
    for p in open("attempts.txt",encoding="utf-8").read().split("\n"):
        q=next((f"{p}/{f}" for f in("joined.txt","reply.txt") if os.path.isfile(f"{p}/{f}")),None)
        if not q: continue
        t=open(q,encoding="utf-8",errors="replace").read()
        if "SONG " not in t: continue
        r,y,u=look(t); uses+=u; N["songs"]+=1; N["layer lines"]+=y
        for k in {x[0] for x in r}: K[k]+=1
        for x in r: N[x[0]]+=1; ex[x[0]].append((q.split("/f200/")[1],)+x[1:])
    print(N,"uses",uses); print("songs with",K)
    for k,v in ex.items(): print(k,*v[:8],sep="\n   ")
    open("cases.tsv","w",encoding="utf-8",newline="\n").write("\n".join("\t".join(map(str,(k,)+x)) for k,v in ex.items() for x in v))
