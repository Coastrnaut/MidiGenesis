import sys,json,os
sys.path.insert(0,"docs/lab/research-review-audit/lifting-the-e64-marks"); A=sys.argv; S="docs/lab/research-review-audit/lifting-the-e64-marks/causes.py"
W="C:/GIT/MidiGenesis-tmp/research-r/r98chk"; sys.argv=["x","C:/GIT/MidiGenesis-tmp/check-751711186f/bin/midigenesis_ws.exe","tests/fixtures/r6/main/songs",W+"/rows.json",W+"/n","-"]
src=open(S,encoding="utf-8").read(); src=src[:src.index("def load")]; exec(src)
D='C:/GIT/MidiGenesis-out/rc1/offline/E64-r2/E-64/'; st=json.load(open(D+"steps.json",encoding="utf-8"))["songs"][0]["calls"]["analyze_plan"]
old={m["id"] for m in json.load(open(D+"recorded/call-%04d.json"%st,encoding="utf-8"))["result"]["report"]["metrics"]}; moved={}
for s in("main-09","main-13","main-15","main-24"):
    p=f"{SONGS}/{s}.mgl"; f,_=export(p,f"{W}/n/{s}","mid"); a,_=analyse(p); b,_=analyse(f)
    for k in a:
        x,y=a[k].get("normalized",a[k].get("value")),b[k].get("normalized",b[k].get("value"))
        if x!=y and not(isinstance(x,(int,float)) and isinstance(y,(int,float)) and abs(x-y)<=1e-9): moved.setdefault(k,[]).append(s[-2:])
new=set(a)-old; print(len(old),len(a),"new",len(new),"new and moved",len(new&set(moved))); print([k for k in a[next(iter(a))]][:12])
for k in sorted(new&set(moved)): print(k,moved[k],"marked twin" if k.replace("_v2","") in MARKED and k.endswith("_v2") else "")
