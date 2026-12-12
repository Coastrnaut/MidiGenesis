"""Second count of RP-031 adherence from the raw score files. Shares no code with xc13_adherence.py."""
import json,csv,glob,math
X="C:/GIT/MidiGenesis-tmp/xc13/"; S=X+"score-e63-20261212T144025/"
v={(r['brief'],r['arm']):r for r in csv.DictReader(open("C:/GIT/MidiGenesis-tmp/xc13-tables-20261212T151907/values.csv"))}
C={}; bad=0
for arm in ("A","B","C","D","R","C2"):
  for i in range(1,31):
    b=f"P{i:03d}"
    fs=[S+f"R/stdout/{b}.txt"] if arm=="R" else glob.glob(S+f"{arm}/stdout/{b}_s*-e?.txt")
    if arm=="D" and fs:
      top=json.load(open(X+f"rank-d-20261212T143451/stdout/{b}.txt"))["result"]["ranking"]["order"][0]
      assert top["rank"]==0; fs=[f for f in fs if f"_s{int(top['id'].split('-')[1])}-e" in f]
    assert len(fs) in ((1,) if arm=="R" else (0,5)),(arm,b,len(fs))
    sh=[]
    for f in fs:
      a=[q["met"] for q in json.load(open(f))["result"]["attributes"] if q["met"] is not None]; sh.append(sum(a)/len(a))
    C[arm,b]=sum(sh)/len(sh) if sh else 0.0
    bad+=abs(C[arm,b]-float(v[b,arm]["e63_itt"]))>1e-9
print("cells",len(C),"differences",bad)
for x in "ABD":
  d=[round(C["C",f"P{i:03d}"]-C[x,f"P{i:03d}"],9) for i in range(1,31)]; d=[q for q in d if q]
  r=[sum(abs(e)<abs(q) for e in d)+(sum(abs(e)==abs(q) for e in d)+1)/2 for q in d]
  W=sum(a for a,q in zip(r,d) if q>0); n={0:1}
  for a in r:
    m=dict(n)
    for s,c in n.items(): m[s+a]=m.get(s+a,0)+c
    n=m
  print("C vs",x,"non-zero",len(d),"higher",sum(q>0 for q in d),"lower",sum(q<0 for q in d),"W+",W,"p",sum(c for s,c in n.items() if s>=W)/2**len(d))
