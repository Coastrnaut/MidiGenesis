import csv,re
P='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/paper/'
F={'M':open(P+'manuscript.md',encoding='utf-8').read().split('\n'),'T':open(P+'technical-report.md',encoding='utf-8').read().split('\n')}
norm=lambda s:s.replace('\u2212','-').replace(',','') 
def forms(p):
    p=p.replace(',',''); q={p,p.lstrip('+-')}
    if '.' in p:
        a=p.lstrip('+-').rstrip('0').rstrip('.'); q|={a}
        if p.lstrip('+-').startswith('0.'): q.add(p.lstrip('+-')[1:])
    if 'e' in p: m,e=p.split('e'); q|={f'{m}e{int(e)}',f'{m} x 10^{int(e)}'}
    return q
def has(p,l): return any(re.search(r'(?<![\d.])'+re.escape(f)+r'(?!\d|\.\d)',norm(l)) for f in forms(p))
bad=[];mv=[]
for s in ('x17','x8','more','rc1','paid','posthoc'):
    for r in csv.DictReader(open(s+'.tsv',encoding='utf-8'),delimiter='\t'):
        ok=0
        for w in r['where'].split():
            m=re.match(r'([MT]):(\d+)(?:-(\d+))?$',w)
            if not m: bad.append((s,w,'format',r['what'])); continue
            L=F[m[1]]; a=int(m[2]); b=int(m[3] or a)
            if any(has(r['printed'],L[i-1]) for i in range(a,b+1)): ok=1; continue
            near=[i for i in range(max(1,a-14),min(len(L),b+14)+1) if has(r['printed'],L[i-1])]
            mv.append((s,w,r['what'],r['printed'],near[:6]))
for x in mv: print(x)
print(len(mv),bad)
# relocate: per part and cited place, prefer the nearby line that holds the most values of the same place
from collections import Counter,defaultdict
R=[]; G=defaultdict(list)
for s in ('x17','x8','more','rc1','paid','posthoc'):
    for r in csv.DictReader(open(s+'.tsv',encoding='utf-8'),delimiter='\t'):
        r['part']=s; R.append(r)
        for w in r['where'].split(): G[s,w].append(r['printed'])
best={}
for (s,w),v in G.items():
    m=re.match(r'([MT]):(\d+)(?:-(\d+))?$',w); L=F[m[1]]; a=int(m[2]); b=int(m[3] or a)
    c={i:sum(has(p,L[i-1]) for p in v) for i in range(max(1,a-45),min(len(L),b+45)+1)}; best[s,w]=c
un=[]
for r in R:
    out=[]
    for w in r['where'].split():
        c=best[r['part'],w]; m=re.match(r'([MT]):(\d+)(?:-(\d+))?$',w); a,b=int(m[2]),int(m[3] or m[2]); L=F[m[1]]
        h=[i for i in c if has(r['printed'],L[i-1])]
        if h: out.append(f'{m[1]}:{max(h,key=lambda i:(c[i]-abs(i-a)/15,))}')
    if not out: un.append((r['part'],r['where'],r['what'],r['printed'],r['recomputed'],r['verdict']))
    r['where']=' '.join(dict.fromkeys(out)) or r['where']+' (value not found there)'
print('UNRESOLVED',len(un)); [print(' ',u) for u in un]
K=['part','where','what','printed','recomputed','record','rule','verdict']
D='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/research-review-audit/rp413-statistics-recheck.tsv'
with open(D,'w',encoding='utf-8',newline='') as f:
    w=csv.DictWriter(f,K,delimiter='\t',lineterminator='\n'); w.writeheader(); w.writerows(R)
print(len(R),Counter(r['verdict'] for r in R)); [print([r[k] for k in K]) for r in R if r['verdict']=='DIFFERS']
