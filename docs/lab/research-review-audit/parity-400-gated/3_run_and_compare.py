import glob,hashlib,json,os,subprocess,sys
T="C:/GIT/MidiGenesis-tmp/"; W=T+"research-r/parity400-gated/"; O="C:/GIT/MidiGenesis-out/runs/1 AI - Claude/"
sh=lambda p: hashlib.sha256(open(p,"rb").read()).hexdigest() if os.path.exists(p) else None
arg=[]
for p,o in (("funk","funk"),("industrial","industrial metal")):
    s=open(T+p+"/cli/status.tsv",encoding="utf-8",newline="").read(); n=s.count(O+o+"/"); s=s.replace(O+o+"/",W+"cat/"+p+"/"); print(p,"paths changed",n,"left",s.count("MidiGenesis-out"))
    open(W+p+"-status.tsv","w",encoding="utf-8",newline="").write(s); arg+=["--catalogue",W+"cat/"+p,"--status",W+p+"-status.tsv","--profile",p]
r=subprocess.run([sys.argv[1],"factory","parity",*arg,"--out",W+"orig-400.json"],capture_output=True,text=True,timeout=110,env={**os.environ,"QT_QPA_PLATFORM":"offscreen"})
print("exit",r.returncode,r.stdout[-700:],r.stderr[:300])
a=json.load(open(T+"f-programme/parity400b/parity-400.json",encoding="utf-8")); b=json.load(open(W+"orig-400.json",encoding="utf-8"))
A={(x["profile"],x["number"]):x for x in a["rows"]}; B={(x["profile"],x["number"]):x for x in b["rows"]}
d=[k for k in A if A[k]!=B.get(k)]; print("totals equal",a["totals"]==b["totals"],"rows that differ from December:",len(d)); [print(k,A[k],B[k]) for k in d[:4]]
c=[0,0]
for p,n in A:
    x=T+f"f-programme/parity400b/parity-400.songs/{p}/{n}/attempt-1/"; y=W+f"orig-400.songs/{p}/{n}/attempt-1/"
    c[0]+=sh(x+"chart.mgchart")==sh(y+"chart.mgchart"); c[1]+=sh(x+"song.mid")==sh(y+"song.mid")
print("same chart, same MIDI file, of 400:",c,"file sha256",sh(W+"orig-400.json"))
