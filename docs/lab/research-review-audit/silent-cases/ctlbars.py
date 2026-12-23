"""Controls written in a pattern bar that no use plays. Bars of a line = number of '|' parts, or for M without '|' the lengths summed (16 steps a bar): candidates only, read by hand."""
import re,os,collections
from cases import parse
def scan(t):
    P={};cur=None;S=[];sec=None;steps=16
    for n,l in enumerate(t.replace("\r","").split("\n"),1):
        l=l.strip();w=l.split()
        if not w or l[0]=="#": continue
        if l.upper()=="END OF SONG": break
        if w[0]=="METRE" and sec is None and len(w)>1: a,b=w[1].split("/")[:2] if "/" in w[1] else("4","4"); steps=int(re.sub(r"\D.*","",a) or 4)*16//int(re.sub(r"\D.*","",b) or 4)
        if w[0]=="PAT":
            sec=None; cur=P[w[1]]=dict(bars=0,ctl=[],lane=w[2] if len(w)>2 else "")
            if len(w)>3 and w[2]=="=" and w[3] in P: b=P[w[3]]; cur.update(bars=b["bars"],lane=b["lane"],copy=True,base=w[3]); cur["at"]=0
            cur.setdefault("at",0)
        elif w[0]=="SECTION": cur=None; sec=dict(uses=[]); S.append(sec)
        elif cur is not None:
            body=l.split(":")[0] if w[0]=="G" else l
            if w[0]=="BAR" and len(w)>1 and w[1].isdigit(): cur["at"]=int(w[1])-1
            elif w[0] in("BEND","DIP","SWELL","CC"):
                m=re.match(r"\S+ (?:\d+ )?(\d+):",l); cur["ctl"].append((n,int(m.group(1))-1 if m else cur["at"],l))
            elif w[0].isalpha() and w[0].islower(): cur["bars"]=max(cur["bars"],cur["at"]+max(1,l.count("|")+1))
            elif w[0] in("G","M","S","N"):
                k=body.count("|")+1
                if w[0]=="M" and k==1: k=max(1,round(sum(float(x) for x in re.findall(r"(?<=\s)(\d+(?:\.\d+)?)(?=\s|$)",re.sub(r"@\d+","",l)))/steps))
                cur["at"]+=k; cur["bars"]=max(cur["bars"],cur["at"])
        elif sec is not None and re.match(r"[\d:,\-]+$",w[0]) and len(w)>1 and w[1]!="mute" and w[2:3]!=["from"]:
            for part in l[len(w[0]):].split(","):
                p=part.split()
                if p and p[0] in P: sec["uses"].append((w[0],p[0],p[1:]))
    seen=collections.defaultdict(set)
    for s in S:
        for pl,name,o in s["uses"]:
            N=max(1,P[name]["bars"]); f=next((int(x[5:]) for x in o if re.match(r"from=\d+$",x)),1)-1; i=0
            for r in pl.split(","):
                a=re.findall(r"\d+",re.sub(r":\d+(?:-\d+)?","",r)) 
                if not a: continue
                L=int(a[-1])-int(a[0])+1
                for _ in range(max(1,L)):
                    seen[name].add((f+i)%N); i+=1
            if "loop" in o: seen[name]|=set(range(N))
    out=[]
    for name,p in P.items():
        for n,b,l in p["ctl"]:
            if b<p["bars"] and b not in seen[name] and not any(q.get("base")==name and b in seen[k] for k,q in P.items()): out.append((n,name,p["lane"],b+1,p["bars"],sorted(x+1 for x in seen[name]),l))
    global late; late+=sum(b>=p["bars"] for p in P.values() for n,b,l in p["ctl"])
    return out,sum(len(p["ctl"]) for p in P.values())
late=0
if __name__=="__main__":
    print("planted",[len(scan(open(f"planted/{f}.mgchart",encoding="utf-8").read())[0]) for f in("4a_control_played","4b_control_in_a_bar_never_played")])
    tot=0;songs=collections.Counter();rows=[]
    for p in open("attempts.txt",encoding="utf-8").read().split("\n"):
        q=next((f"{p}/{f}" for f in("joined.txt","reply.txt") if os.path.isfile(f"{p}/{f}")),None)
        if not q: continue
        o,c=scan(open(q,encoding="utf-8",errors="replace").read()); tot+=c
        for r in o: rows.append((q.split("/f200/")[1],)+r); songs[q]+=1
    print("control lines",tot,"never played",len(rows),"songs",len(songs))
    open("ctl.tsv","w",encoding="utf-8",newline="\n").write("\n".join("\t".join(map(str,r)) for r in rows))
    for r in rows[:14]: print(r)

    print("written after the last notes (the program warns)",late)
