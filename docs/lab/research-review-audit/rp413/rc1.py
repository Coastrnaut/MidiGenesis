import hashlib, re
from collections import Counter
from lib import *
O='C:/GIT/MidiGenesis-out/rc1/offline/'
P='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/paper/'
def L(e,f,rr='r2'): return jload(f'{O}{e}-{rr}/E-{e[1:]}/{f}')
T=Table(); A=T.add
# hashes printed in Table T16
bad=[];n=0
for ln in open(P+'technical-report.md',encoding='utf-8'):
    m=re.match(r'\| (E\d\d) \|.*\| (E\d\d-r\d) \| `([0-9a-f]{16})` \|',ln)
    if m:
        p=f'{O}{m[2]}/E-{m[1][1:]}/result.json'
        import os
        if not os.path.exists(p): p=f'{O}{m[2]}/result.json'
        n+=1; h=hashlib.sha256(open(p,'rb').read()).hexdigest()
        if not h.startswith(m[3]): bad.append(m[1])
print('result files hashed',n,'not equal',bad)
# E02
d=L('E02','pairs.json')['S3.flat']['diffs']; w=signed_rank(d)
A('M:1143 T:1518','E02 shift','0.5',hl(d),'E02 pairs'); A('M:1143 T:1518','E02 mean','0.417',st.fmean(d),'E02 pairs'); A('M:1143 T:1518','E02 interval',('0.25','0.5'),boot(d,hl,2000),'E02 pairs',.01)
A('M:1143 T:1518','E02 p','6.1e-5',w[0],'E02 pairs'); A('M:1143','E02 zeros',10,24-w[4],'E02 pairs')
# E03
u=defaultdict(list); full=defaultdict(list)
for r in L('E03','per-song.json')['units']: u[r['param']].append(round(r['rho']-.9,9)); full[r['param']].append(r['rho'])
med={k:st.median(v) for k,v in full.items()}
for k,p in (('tension','0.993'),('density','0.997'),('energy','0.996'),('velocity','0.996'),('swing','1.0')): A('M:1144',f'E03 median {k}',p,med[k],'E03 per-song')
A('M:1144 T:1519','E03 tension interval',('0.990','0.997'),boot(full['tension'],st.median),'E03 per-song',.001)
p3={k:signed_rank(v)[0] for k,v in u.items()}; A('M:1144 T:1519','E03 largest p','0.00057',max(p3.values()),'E03 per-song')
units=L('E03','per-song.json')['units']; dz=[r for r in units if r['param']=='swing']
A('M:1144 T:1519','E03 swing dead zones',60,sum(len(r['dead_zones']) for r in dz),'E03 per-song'); A('M:1144','E03 dead-zone share','0.083',sum(len(r['dead_zones']) for r in dz)/sum(r['pairs'] for r in dz),'E03 per-song')
# E04
c=L('E04','cases.json'); cs=[x for x in c['cases'] if x.get('motif')]; A('M:1145 T:1520','E04 found',670,sum(x['motif']['flag'] for x in cs),'E04 cases')
g=defaultdict(list)
for x in c['cases']: g[x['song']].append(bool(x.get('motif') and x['motif']['flag']))
G=list(g.values()); A('M:1145 T:1520','E04 refusals as misses','0.997',st.fmean(map(st.fmean,G)),'E04 cases'); A('M:1145 T:1520','E04 its interval',('0.990','1.0'),boot2(G,lambda q:st.fmean(map(st.fmean,q))),'E04 cases',.002)
for s,k,n_,q,iv in (('a',102,166,'0.61',('0.52','0.71')),('b',146,168,'0.87',('0.77','0.95'))):
    rows=[x for x in c['negatives'] if x['source']==s and not x['related']]; g=defaultdict(list)
    for x in rows: g[x['motif_song']].append(x['motif']['flag'])
    A('M:1145 T:1520',f'E04 false positives {s}',k,sum(map(sum,g.values())),'E04 cases'); A('M:1145 T:1520',f'E04 n {s}',n_,len(rows),'E04 cases'); A('M:1145 T:1520',f'E04 rate {s}',q,k/n_,'E04 cases')
    A('M:1145 T:1520',f'E04 interval {s}',iv,boot(list(g.values()),lambda q:sum(map(sum,q))/sum(map(len,q))),'E04 cases',.01)
pos=defaultdict(list);neg=defaultdict(list)
for x in cs: pos[x['song']].append(x['motif']['score'])
for x in c['negatives']:
    if not x['related']: neg[x['motif_song']].append(x['motif']['score'])
def auc(songs):
    p=Counter();q=Counter()
    for s in songs: p.update(pos[s]); q.update(neg[s])
    return sum(a*b*((x>y)+.5*(x==y)) for x,a in p.items() for y,b in q.items())/(sum(p.values())*sum(q.values()))
sg=sorted(pos); A('M:1167 T:1521','E04 ROC AUC','0.81',auc(sg),'E04 cases'); A('M:1167 T:1521','E04 AUC interval',('0.74','0.87'),boot(sg,auc,4000),'E04 cases',.01)
A('M:1169 T:1522','E04 screen finds',670,sum(x['screen']['flag'] for x in cs),'E04 cases')
print('E04 share of songs with a false flag', {s:(sum(any(x['motif']['flag'] for x in c['negatives'] if x['source']==s and not x['related'] and x['motif_song']==m) for m in sg)) for s in 'ab'})
# E05 E06 E08
i5=L('E05','items.json'); inv=[x for x in i5 if x['label']=='invalid']; A('M:1146 T:1526','E05 n',600,len(inv),'E05 items'); A('M:1146','E05 passed',0,sum(x['lint']=='passed' for x in inv),'E05 items'); A('M:1146 T:1526','E05 texts',471,len({x['sha256'] for x in inv}),'E05 items')
A('M:1146 T:1526','E05 classes',12,len({x['class'] for x in inv}),'E05 items')
i6=L('E06','cases-result.json'); al=[x for x in i6 if x['condition']=='adjacent' and x['locks']=='on']; A('M:1147 T:1527','E06 n',300,len(al),'E06 cases'); A('M:1147','E06 refused',0,sum(not x['committed'] for x in al),'E06 cases')
h=L('E08','histories.json')['histories']; k=[x for x in h if x['stop']['killed']]; A('M:1148 T:1529','E08 n',1000,len(h),'E08 histories'); A('M:1148 T:1529','E08 killed',595,len(k),'E08 histories'); A('M:1148','E08 lost',0,sum(bool(x['recovery']['lost']) for x in h),'E08 histories')
for e,n_,p0,p,up in (('E05',600,.05,'4.3e-14','0.0064'),('E06',300,.1,'1.9e-14','0.0126'),('E08',1000,.01,'0.000043','0.0038'),('E08 killed',595,.01,'0.0025','0.0064')): A('M:1146-1148 T:1526-1529',e+' p',p,(1-p0)**n_,'counts'); A('M:1146-1148 T:1526-1529',e+' upper limit',up,wilson(0,n_)[1],'counts')
# E07
z=L('E07','units.json'); ob=[x for x in z if x['status']=='observed']; A('M:1106 T:1528','E07 notes',68580,sum(x['notes_a'] for x in ob),'E07 units'); A('M:1106 T:1528','E07 exact',68580,sum(x['exact'] for x in ob),'E07 units'); A('M:1106','E07 items',50,len(ob),'E07 units')
# E10
ev=defaultdict(int)
for x in L('E10','cells.json'):
    if x['arm'] in('unguarded','random'): ev[x['song']]+=int(x['event'])*(1 if x['arm']=='unguarded' else -1)
w=signed_rank(ev.values()); A('M:1149 T:1531','E10 p','0.125',w[0],'E10 cells'); A('M:1149','E10 songs that differ',3,w[4],'E10 cells'); A('M:1149','E10 shift','0.0',hl(list(ev.values())),'E10 cells')
# E17
b=L('E17','result.json')['primary']['by_song']; vals=b.values() if isinstance(b,dict) else b
print('E17 sample',str(list(vals)[:2])[:300])
# E32
ps=list(jload(O+'E32-r3-analysis/envelope.json')['result']['result']['primary']['per_song'].values()); m=st.fmean(ps); se=st.stdev(ps)/math.sqrt(24); A('M:1207 T:1575','E32 mean','0.496',m,'E32 envelope'); A('M:1207 T:1575','E32 interval (t)',('0.282','0.710'),(m-2.0686576*se,m+2.0686576*se),'E32 envelope'); A('M:1208 T:1576','E32 p','0.9963',t_upper((m-.8)/se,23),'E32 envelope'); A('M:1208 T:1576','E32 MDE','0.264',.52*st.stdev(ps),'E32 envelope'); print('E32 per song', sorted(ps))
# E39
print('E39',str(L('E39','result.json','r3'))[:200] if os.path.exists(O+'E39-r3/E-39/result.json') else list(jload(O+'E39-r3/result.json')))
# E41
q=L('E41','pairs.json'); dec=[x for x in q if x['kind'] in('invariant','equivariant')]; ct=Counter(x['state'] for x in dec); print('E41',ct,Counter(x['kind'] for x in q))
A('M:1111 T:1545','E41 held',817,ct['held'],'E41 pairs'); A('M:1111','E41 declared',898,len(dec),'E41 pairs'); A('M:1111','E41 of checked','0.990',817/825,'counts'); A('M:1111','E41 of declared','0.910',817/898,'counts')
# E42
br=defaultdict(list); F='tempo metre key length_bars section_count'.split(); mt=0
for x in L('E42','pairs.json')['pairs']: br[x['brief']].append(all(x['fields'][f]['verdict']=='same' for f in F)); mt+=x['fields']['metre']['verdict']=='same'
G=list(br.values()); sh=lambda q:sum(map(sum,q))/sum(map(len,q)); A('M:1112 T:1546','E42 agreement','0.971',sh(G),'E42 pairs'); A('M:1112','E42 metre','0.971',mt/240,'E42 pairs'); A('M:1112 T:1546','E42 interval',('0.929','1.0'),boot(G,sh),'E42 pairs',.01)
print('E42 briefs with a miss',[(k,10-sum(v)) for k,v in br.items() if not all(v)])
# E47
r=L('E47','result.json'); d=[x['difference'] for x in r['song_differences']]; w=signed_rank(d); A('M:1156 T:1549','E47 shift','0.102',hl(d),'E47 result'); A('M:1156 T:1549','E47 interval',('0.067','0.144'),boot(d,hl,3000),'E47 result',.005); A('M:1156 T:1549','E47 p','0.00014',w[0],'E47 result'); A('M:1156 T:1549','E47 MDE','0.062',.519*st.stdev(d),'E47 result')
A('M:1156 T:1549','E47 scored pairs',283,sum(x['pairs']-x['skipped'] for x in r['coverage']),'E47 result'); print('E47 mean difference',st.fmean(d))
# E48
v=L('E48','statement-verdicts.json'); print('E48',Counter((x['label'],x['flagged'],x['not_checkable']) for x in v)); bad=[x for x in v if x['label'] in('contradicted','unsupported')]; A('M:1113 T:1551','E48 caught',200,sum(x['flagged'] for x in bad),'E48 verdicts'); A('M:1113','E48 false flags',0,sum(x['flagged'] for x in v if x['label']=='supported'),'E48 verdicts')
A('M:1114 T:1552','E49 bound','0.000075',3/40010,'counts')
# E50
co=L('E50','per-code.json')
for a,b_,p,iv,pv,sg_,pl in (('C','B','0.036',('0.0','0.084'),'0.0416','0.125','M:1157 T:1553'),('D','C','0.013',('0.0','0.038'),'0.15','0.25','M:1177 T:1554')):
    d=[x[a]-x[b_] for x in co]; t=st.fmean(d)/(st.stdev(d)/math.sqrt(len(d))); A(pl,f'E50 {a}-{b_}',p,st.fmean(d),'E50 per-code'); A(pl,f'E50 {a}-{b_} interval',iv,boot(d,st.fmean),'E50 per-code',.013); A(pl,f'E50 {a}-{b_} p',pv,t_upper(t,len(d)-1),'E50 per-code'); A(pl,f'E50 {a}-{b_} sign test',sg_,.5**sum(x!=0 for x in d),'E50 per-code')
A('M:1157','E50 p, more digits','0.04162065',t_upper((lambda d:st.fmean(d)/(st.stdev(d)/math.sqrt(len(d))))([x['C']-x['B'] for x in co]),82),'E50 per-code')
# E11 E60 E64 E65
r=L('E11','result.json'); bp=r['secondary']['by_pool']; A('M:1108 T:1532','E11 pass',36,min(sum(bool(x['top_pass'][k]) for x in bp) for k in bp[0]['top_pass']),'E11 result'); A('M:1108','E11 pools where they differ',0,sum(len(set(x['top_pass'].values()))>1 for x in bp),'E11 result')
q=L('E60','cases-result.json'); print('E60',Counter((x['class'],x['refused']) for x in q))
q=L('E64','cells.json')['cells']; mv=set(); fl=set(); nm=0; sgs=set()
for x in q:
    for k in ('moved_crossing','moved_project','moved_smf','writer_moved'):
        if x['arm']=='null':
            for y in x[k]:
                nm+=1; sgs.add((k,x['song'])); mv.add(y if isinstance(y,str) else str(y))
    fl|=set(map(str,x.get('format_loss') or []))
A('M:1116 T:1557','E64 metrics that moved',39,len(mv),'E64 cells'); A('M:1116','E64 moves',206,nm,'E64 cells'); A('M:1116','E64 songs',10,len({s for _,s in sgs}),'E64 cells'); A('M:1116 T:1557','E64 format loss',29,len(fl),'E64 cells'); A('M:1116','E64 both',3,len(fl&mv),'E64 cells'); print({k for k,_ in sgs})
q=L('E65','per-preset.json')['presets']; A('M:1117 T:1558','E65 passes',87,sum(x['pass'] for x in q),'E65 per-preset'); A('M:1117','E65 cells',1368,sum(x['cells'] for x in q),'E65 per-preset'); A('M:1117','E65 presets with a pass',5,sum(x['pass']>0 for x in q),'E65 per-preset'); A('M:1117','E65 silent',0,sum(x['silent'] for x in q),'E65 per-preset'); print('E65 non-default cells',sum(x['cells'] for x in q if not x['default']))
# Holm over 17
ps={'E02':6.103515625e-05,'E03':0.000573277473449707,'E04':0.,'E05':.95**600,'E06':.9**300,'E08':.99**1000,'E10':.125,'E47':0.00013905763626098633,'E50':0.04162065205950783}
ks=list(ps)+['E17','E29','E31','E32','E43','E52','E59','E63']; H=dict(zip(ks,holm([ps.get(k,1.) for k in ks])))
for k,p in (('E02','0.00079'),('E03','0.0063'),('E05','6.5e-13'),('E06','3.0e-13'),('E08','0.0006'),('E10','1'),('E47','0.0017'),('E50','0.416')): A('M:1143-1157',f'{k} Holm over 17',p,H[k],'raw p values')
T.save('rc1.tsv')
