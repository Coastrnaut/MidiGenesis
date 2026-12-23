import json,os,collections,copy
R="C:/GIT/MidiGenesis-out/rc1/offline/E51-r2/E-51"
def look(o,path,out):   # every object that looks like a finding: has two of the four key fields
    if isinstance(o,dict):
        n=sum(k in o for k in("subtype","voices","evidence","tick"))
        if n>=2 or "rule_id" in o: out[(".".join(path)[-45:],"ok" if isinstance(o.get("rule_id"),str) and o["rule_id"] else "NO RULE",n)]+=1
        for k,v in o.items(): look(v,path+[k],out)
    elif isinstance(o,list):
        for x in o: look(x,path,out)
first={}
for top in("reference","recorded","songs","split","split-gen"):
    C=collections.Counter(); nf=0; bad=[]
    for r,d,fs in os.walk(R+"/"+top):
        d[:]=[x for x in d if "holdout" not in x.lower() and "steer" not in x.lower()]
        for n in fs:
            if not n.endswith(".json") or "holdout" in n.lower() or "steer" in n.lower(): continue
            o=json.load(open(r+"/"+n,encoding="utf-8")); nf+=1; c=collections.Counter(); look(o,[],c); C+=c
            if any(k[1]=="NO RULE" for k in c): bad.append(n)
            if top=="reference" and any(k[1]=="ok" for k in c) and "p" not in first: first["p"]=o
    print(top,nf); [print("   ",v,k) for k,v in sorted(C.items(),key=str)[:14]]; print("    files with one lacking:",len(bad),bad[:2])
o=copy.deepcopy(first["p"]); done=[False]
def plant(x):
    if done[0]: return
    if isinstance(x,dict):
        if "rule_id" in x: del x["rule_id"]; done[0]=True; return
        for v in x.values(): plant(v)
    elif isinstance(x,list):
        for v in x: plant(v)
plant(o); c=collections.Counter(); look(o,[],c); print("planted:",dict(c))
