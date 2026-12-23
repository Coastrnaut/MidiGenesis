import glob,hashlib,os,shutil
OLD="C:/GIT/MidiGenesis-tmp/f-programme/parity400b/parity-400.songs/funk/"; W="C:/GIT/MidiGenesis-tmp/research-r/parity400-gated/cat/funk/"
sh=lambda p: hashlib.sha256(open(p,"rb").read()).hexdigest()
for n in ("001","002","031","060","061","073","146"):
    a=sh(OLD+n+"/attempt-1/chart.mgchart"); t=glob.glob(W+n+" *")[0]
    fs=[f for f in glob.glob("C:/GIT/MidiGenesis-tmp/funk/old-v3-from-out/"+n+"*/**/*",recursive=True) if os.path.isfile(f) and "holdout" not in f.lower()]
    hit=[f for f in fs if sh(f)==a]; print(n,[os.path.basename(f) for f in hit],len(fs),[f for f in os.listdir(t)][:8])
    if hit:
        for f in fs:
            if f.endswith((".txt",".mid",".mgchart")): shutil.copy2(f,t+"/"+os.path.basename(f))
