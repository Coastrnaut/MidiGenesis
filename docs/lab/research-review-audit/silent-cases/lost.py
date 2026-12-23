import subprocess,json,re,time,collections,os
from cases import parse
B="C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin/midigenesis.exe"
hit=[l.split("\t") for l in open("cases.tsv",encoding="utf-8").read().split("\n") if l.startswith("layer")]
shown=False
for f in sorted({h[1] for h in hit}):
    p="real/"+f.split("/")[0]+"_"+f.split("/")[3]; o=f"{p}-occ-{int(time.time())}.json"
    subprocess.run([B,"midi-export",p+".mgchart","--dialect","funk","--out",o[:-5]+".mid","--occurrences",o],capture_output=True,timeout=60)
    J=json.load(open(o,encoding="utf-8")); ev=next(v for v in J.values() if isinstance(v,list) and len(v)>100)
    if not shown: print(list(J),json.dumps(ev[0])[:500]); shown=True
    S=[s["name"] for s in parse(open(p+".mgchart",encoding="utf-8").read())[1]]
    for h in [h for h in hit if h[1]==f]:
        sec=h[3].split("| section ")[1].rsplit(" (",1)[0]; i=S.index(sec)+1; m=re.match(r"LAYER (\S+) from (\S+)",h[3]); c=collections.Counter()
        for e in ev:
            s=json.dumps(e)
            if re.search(rf'@s{i}\.',s): c[e.get("lane") or e.get("track")]+=1
        print(f.split("/")[0],f.split("/")[3],sec,"|",h[3].split(" | ")[0][:60],dict((k,v) for k,v in c.items() if re.search("TPT|Trump|Sax|Bone|Tromb|Solo",k,re.I)))
