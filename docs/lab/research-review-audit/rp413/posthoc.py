import csv
from collections import Counter
from lib import *
W='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/'; OUT='C:/GIT/MidiGenesis-out/'
csv.field_size_limit(10**9); rows=list(csv.DictReader(open(W+'claude-code-arm/paired/cell-inventory.tsv',encoding='utf-8'),delimiter='\t'))
T=Table(); A=T.add; q='cells.jsonl via cell-inventory.tsv'; cache={}
def cell(r):
    f,_,n=r['cells_file:line'].rpartition(':'); assert not any(w in f.lower() for w in('holdout','steer','codex'))
    if f not in cache: cache[f]=open(OUT+f,encoding='utf-8').read().splitlines()
    return json.loads(cache[f][int(n)-1])
for r in rows:
    if r['line'] in('RP031','P3','RR-4','R-5') and 'cells.jsonl' in r['cells_file:line']: r['c']=cell(r)
rp=[r for r in rows if r['line']=='RP031' and r['arm']=='claude-direct-mgl']; print(Counter((r['lane_folder'],r['settings']) for r in rp).most_common(8))
D_=[r for r in rp if 'repairs=0' in r['settings']]; V=[r for r in rp if 'repairs=1' in r['settings']]
A('M:1619','fresh plans accepted',59,sum(r['status']=='ok' for r in D_),q); A('M:1619','fresh plans',300,len(D_),q)
rf=[r for r in V if r['c']['repairs']>=1]; A('M:1619','refused plans',101,len(rf),q); A('M:1619','repaired',38,sum(r['status']=='ok' for r in rf),q)
g=defaultdict(list); d=defaultdict(list)
for r in rf: g[r['prompt_id']].append(r['status']=='ok')
for r in D_: d[r['prompt_id']].append(r['status']=='ok')
x={p:st.fmean(g[p])-st.fmean(d[p]) for p in g}; v=list(x.values()); print('briefs',len(v)); A('M:1619','difference per brief','0.198',st.fmean(v),q); A('M:1619','its 90% interval',('0.112','0.284'),boot(v,st.fmean,lo=.05,hi=.95),q,.006)
A('M:1619','higher',20,sum(a>1e-9 for a in v),q); A('M:1619','same',3,sum(abs(a)<=1e-9 for a in v),q); A('M:1619','lower',7,sum(a<-1e-9 for a in v),q)
lines={'D':D_,**{l:[r for r in rows if r['line']==l] for l in('RR-4','R-5')}}
for l,n in(('D',59),('R-5',43),('RR-4',60)): A('M:1914',l+' accepted',n,sum(r['status']=='ok' for r in lines[l]),q)
# P3
to=[r for r in rows if r['line']=='P3' and r['arm']=='claude-tools']; di=[r for r in rows if r['line']=='P3' and r['arm']!='claude-tools']
k=defaultdict(list); t=defaultdict(list)
for r in di: k[r['prompt_id']].append((r['status']=='ok',r['c']['usd']))
for r in to: t[r['prompt_id']].append(r['status']=='ok')
import itertools
def three(v):
    s=[];c=[]
    for o in itertools.permutations(v,3):
        n=next((i+1 for i,a in enumerate(o) if a[0]),3); s.append(any(a[0] for a in o)); c.append(sum(a[1] for a in o[:n]))
    return st.fmean(s),st.fmean(c)
b3={p:three(v) for p,v in k.items()}; print('all orders of the four direct attempts: accepted',st.fmean(a for a,_ in b3.values()),'cost',st.fmean(c for _,c in b3.values()))
seeds=sorted({int(r['seed']) for r in di}); f3={}
for p in k:
    o=[(r['status']=='ok',r['c']['usd']) for s in seeds for r in di if r['prompt_id']==p and int(r['seed'])==s]; n=next((i+1 for i,a in enumerate(o[:3]) if a[0]),3); f3[p]=(any(a[0] for a in o[:3]),sum(a[1] for a in o[:n]))
print('first three seeds: accepted',st.fmean(a for a,_ in f3.values()),'cost',st.fmean(c for _,c in f3.values()))
A('M:1610','three direct attempts','0.875',st.fmean(a for a,_ in b3.values()),q); A('M:1610','their cost','0.20',st.fmean(c for _,c in b3.values()),q); A('M:1610','one tool attempt','0.833',st.fmean(map(st.fmean,t.values())),q); A('M:1610','its cost','0.36',st.fmean(r['c']['usd'] for r in to),q)
e=[st.fmean(t[p])-b3[p][0] for p in k]; A('M:1610','tools minus three direct','-0.042',st.fmean(e),q); A('M:1610','its 90% interval',('-0.142','0.075'),boot(e,st.fmean,lo=.05,hi=.95),q,.006)
print('cost ratio tools/direct',st.fmean(r['c']['usd'] for r in to)/st.fmean(r['c']['usd'] for r in di))
# median cost per brief
def med(rs,w): 
    s=defaultdict(float)
    for r in rs: s[r['prompt_id']]+=r['c']['usd']
    return st.median(s.values())
A('M:1261 M:34 M:1291','D median USD per brief','0.682',med(D_,0),q)
B_=[r for r in rows if r['line']=='RP031' and r['arm']=='claude-tools']; A('M:1258','B median USD per brief','0.098',med(B_,0),q)
a1=[r for r in V if r['seed'] in('1',)]; print('A seed counts',Counter(r['seed'] for r in V)); 
if len(a1)==30: A('M:1257','A median USD per brief','0.121',med(a1,0),q)
print([ (r['cells_file:line'],r['settings']) for r in rows if r['line']=='RP031' and r['arm']=='aisong-c'][:2])
T.save('posthoc.tsv')
