import glob,hashlib,os,shutil,collections,json
OLD="C:/GIT/MidiGenesis-tmp/f-programme/parity400b/parity-400.songs/"; O="C:/GIT/MidiGenesis-out/runs/1 AI - Claude/"; W="C:/GIT/MidiGenesis-tmp/research-r/parity400-gated/cat/"
sh=lambda p: hashlib.sha256(open(p,"rb").read()).hexdigest()
for prof,name in (("funk","funk"),("industrial","industrial metal")):
    miss=[]; c=collections.Counter()
    dirs={}
    for d in glob.glob(glob.escape(O+name)+"/[0-9][0-9][0-9] *"): dirs[os.path.basename(d)[:3]]=d
    for i in range(1,201):
        n=f"{i:03d}"; p=OLD+prof+"/"+n+"/attempt-1/chart.mgchart"
        if not os.path.exists(p): c["no old chart"]+=1; miss.append(n); continue
        a=sh(p); d=dirs[n]; hit=[f for f in os.listdir(d) if f.endswith((".txt",".mgchart")) and sh(d+"/"+f)==a]
        c[tuple(hit)]+=1
        if not hit: miss.append(n)
        t=W+prof+"/"+os.path.basename(d); os.makedirs(t,exist_ok=True)
        for f in os.listdir(d):
            if "holdout" in f.lower() or not f.endswith((".txt",".mid",".mgchart")): continue
            if prof=="funk" and "v3" in f.lower(): continue
            shutil.copy2(d+"/"+f,t+"/"+f)
    print(prof,dict(c),"no match:",miss)
for n in ("",):
    pass
