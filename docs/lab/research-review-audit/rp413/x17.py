import sys, re, glob, os
from collections import Counter
from lib import *
R='C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/paper-exp/run1/'
P='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/paper/'
T=Table(); A=T.add
B=[b['brief_id'] for b in jload(P+'exp/briefs.json')['briefs']]
an=lambda p: jload(R+p+'.mgproj.analyze.json')
val=lambda d,k: None if k not in d['metrics'] or d['metrics'][k].get('unknown') else d['metrics'][k]['value']
# ---- X1
x1=jlines(R+'x1_pairs.jsonl'); g=[r for r in x1 if r['kind']=='generate']; c=[r for r in x1 if r['kind']!='generate']
A('M:648 T:847','X1 generate identical',72,sum(r['identical_bytes'] for r in g),'x1_pairs'); A('M:648','X1 generate n',72,len(g),'x1_pairs')
A('M:649 T:848','X1 compile identical',60,sum(r['identical_bytes'] for r in c),'x1_pairs'); A('M:649','X1 compile n',60,len(c),'x1_pairs')
x2=jlines(R+'x2_runs.jsonl'); pr=defaultdict(set)
for r in x2:
    if r['arm']=='prose': pr[r['brief_id']].add(r['mid_sha256'])
A('T:850','X1 briefs with 3 outputs',24,sum(len(s)==3 for s in pr.values()),'x2_runs')
# ---- X2
one={(r['brief_id'],r['arm']):r for r in x2 if r['seed']==1}
for k in ('tempo','key','metre'):
    for a in ('prose','structured'): A('M:672 T:877',f'X2 {k} {a}',24,sum(one[b,a]['sat_'+k] for b in B),'x2_runs')
    a=sum(one[b,'prose']['sat_'+k] and one[b,'structured']['sat_'+k] for b in B)
    A('T:882',f'X2 {k} Newcombe 10',('-0.14','0.14'),newcombe(a,0,0,24-a)[1:],'x2_runs')
A('T:877','Wilson 24/24',('0.86','1.00'),wilson(24,24),'formula')
A('T:878','metre all seeds',72,sum(r['sat_metre'] for r in x2 if r['arm']=='prose'),'x2_runs')
A('M:673 T:879','duration all seeds',72,sum(r['sat_duration'] for r in x2 if r['arm']=='prose'),'x2_runs')
want={b['brief_id']:b['preset'] for b in jload(P+'exp/briefs.json')['briefs']}
prof={(b,s):an(f'gen/{b}_prose_s{s}')['composite']['profile'] for b in B for s in range(1,11)}
g=[prof[b,1]==want[b] for b in B]
A('M:674 T:883','genre met prose',6,sum(g),'analyze profile'); A('T:883','Wilson 6/24',('0.12','0.45'),wilson(6,24),'formula')
A('T:927','genre all seeds',18,sum(prof[b,s]==want[b] for b in B for s in (1,2,3)),'analyze profile')
A('M:680 T:933','genre McNemar p','7.6e-6',mcnemar(0,18),'counts'); A('M:680 T:933','genre mid-p','3.8e-6',mcnemar(0,18)-math.comb(18,0)/2**18,'counts')
d=newcombe(6,18,0,0); A('T:933','genre difference','0.75',d[0],'counts'); A('T:934','genre Newcombe 10',('0.51','0.88'),d[1:],'counts')
A('M:1728 T:1073','pieces on one preset',19,Counter(prof[b,1] for b in B).most_common(1)[0][1],'analyze profile')
A('M:1735 T:1096','composites on one preset',190,Counter(prof.values()).most_common(1)[0][1],'analyze profile')
print('presets at seed 1', Counter(prof[b,1] for b in B))
# ---- X3
x3=jload(R+'x3_results.json')['rows']; rho={}; info={}
for r in x3:
    for key,m in (('notes_per_bar_by_level','n'),('velocity_by_level','v')):
        L=r[key]; xs=[float(l) for l in L for _ in L[l]]; ys=[v for l in L for v in L[l]]
        rho[r['param'],r['strategy'],m]=spearman(xs,ys)
    L=r['notes_per_bar_by_level']; mean={l:st.fmean(v) for l,v in L.items()}; sd=math.sqrt(st.fmean(st.variance(v) for v in L.values()))
    ch=mean['0.8']-mean['0.2']; info[r['param'],r['strategy']]=(mean,ch,abs(ch)/mean['0.2'],abs(ch)/sd if sd else None)
D=[v for k,v in rho.items() if k[0]=='density' and k[2]=='n']; EN={k[1]:v for k,v in rho.items() if k[0]=='energy' and k[2]=='n'}; EV=[v for k,v in rho.items() if k[0]=='energy' and k[2]=='v']
A('M:687 T:946','density rho range',('0.88','0.89'),(min(D),max(D)),'x3_results'); A('T:946','Wilson 6/6',('0.61','1.00'),wilson(6,6),'formula')
for l,p in (('0.2','3.3'),('0.4','6.3'),('0.8','9.35')): A('M:687 T:947',f'density mean at {l}',p,st.fmean(v[0][l] for k,v in info.items() if k[0]=='density'),'x3_results')
rat=[v[3] for k,v in info.items() if k[0]=='density']; A('T:948','density change in SDs',(12,51),(min(rat),max(rat)),'x3_results')
A('M:693 T:958','energy rho>=0.8 notes',1,sum(v>=.8 for v in EN.values()),'x3_results'); A('T:958','energy rho range',('0.26','0.89'),(min(EN.values()),max(EN.values())),'x3_results')
A('M:694 T:965','energy rho>=0.8 velocity',0,sum(v>=.8 for v in EV),'x3_results')
pc=[100*v[2] for k,v in info.items() if k[0]=='energy']; A('M:694 T:961','energy change %',(1,19),(min(pc),max(pc)),'x3_results')
rat=[v[3] for k,v in info.items() if k[0]=='energy' and v[3]]; A('T:962','energy change in SDs',('0.5',9),(min(rat),max(rat)),'x3_results')
A('T:959','ambient pulse change','0.125',info['energy','drums_ambient_pulse'][1],'x3_results'); A('T:960','four on floor change','2.2',info['energy','drums_four_on_floor'][1],'x3_results')
A('T:963','rock levels',('13.6','14.6'),(info['energy','drums_rock'][0]['0.2'],info['energy','drums_rock'][0]['0.8']),'x3_results')
# ---- X4
c4=jlines(R+'x4_cases.jsonl')
for cl in ('stale','locked','invalid'): A('M:705-707 T:983-985',f'X4 {cl} refused, unchanged',80,sum(r['refused'] and r['state_unchanged'] for r in c4 if r['class']==cl),'x4_cases')
A('M:708 T:986','X4 control accepted',80,sum(r['ok'] and not r['state_unchanged'] for r in c4 if r['class']=='control'),'x4_cases')
A('M:707 T:985','invalid exit 4',56,sum(r['rc']==4 for r in c4 if r['class']=='invalid'),'x4_cases'); A('M:707 T:985','invalid exit 5',24,sum(r['rc']==5 for r in c4 if r['class']=='invalid'),'x4_cases')
# ---- X5
rows=jload(R+'x567_results.json')['X5']['rows']; gen=[r for r in rows if not r['piece'].startswith('mgl/')]; mg=[r for r in rows if r['piece'].startswith('mgl/')]
lost=lambda r: round(r['events']*(1-r['preserved_fraction']))
A('M:724 T:1015','X5 generated events',57529,sum(r['events'] for r in gen),'x567'); A('M:724 T:1015','X5 events lost, generated',2505,sum(map(lost,gen)),'x567')
A('M:724','X5 lost %','4.4',100*sum(map(lost,gen))/sum(r['events'] for r in gen),'x567'); aff=[r for r in gen if lost(r)]
A('M:723 T:1014','X5 affected',22,len(aff),'x567'); A('M:724 T:1016','X5 per affected piece',(24,302),(min(map(lost,aff)),max(map(lost,aff))),'x567')
A('T:1016','X5 median lost, all 24','84.5',st.median(map(lost,gen)),'x567'); s=[100*lost(r)/r['events'] for r in aff]; A('T:1016','X5 lost % of affected',('1.8','6.2'),(min(s),max(s)),'x567')
A('M:727 T:1029','X5 generated median preserved','0.954',st.median(r['preserved_fraction'] for r in gen),'x567'); A('T:1029','X5 generated min','0.938',min(r['preserved_fraction'] for r in gen),'x567')
A('T:1028','X5 fixtures min','0.993',min(r['preserved_fraction'] for r in mg),'x567'); A('M:727 T:1028','X5 fixtures identical',19,sum(r['identical'] for r in mg),'x567')
A('M:726 T:1029','X5 generated identical',2,sum(r['identical'] for r in gen),'x567'); A('T:1030','Wilson 21/44',('0.34','0.62'),wilson(21,44),'formula'); A('M:731 T:1033','X5 all lost',2521,sum(map(lost,rows)),'x567')
# ---- X6
X6={'melody.phrase_development':('19','-0.105','-1.00'),'melody.leap_recovery':('22','-0.128','-0.93'),'harmony.chord_tone_ratio':('24','-0.442','-1.00'),'melody.stepwise_ratio':('24','-0.256','-1.00'),'melody.motif_recurrence':('24','-0.223','-1.00'),'melody.interval_entropy':('3','0.078','0.83'),'rhythm.accent_alignment':('0','0','0')}
base={b:an(f'gen/{b}_prose_s1') for b in B}; per={(b,k):an(f'x6/{b}_{k}') for b in B for k in ('tempo','velocity','transpose','shuffle')}
ps=[];dif={}
for m,(lw,mn,r) in X6.items():
    d=[val(per[b,'shuffle'],m)-val(base[b],m) for b in B]; dif[m]=d; w=signed_rank(d); ps.append(w[2])
    A('M:744-751 T:1055-1061',f'X6 {m} lower',lw,sum(x<0 for x in d),'x6 analyze'); A('T:1055-1061',f'X6 {m} mean change',mn,st.fmean(d),'x6 analyze'); A('T:1055-1061',f'X6 {m} r',r,w[5],'x6 analyze')
    for k in ('tempo','velocity','transpose'): A('M:744-750 T:1055-1061',f'X6 {m} within 0.05, {k}','11' if (m,k)==('rhythm.accent_alignment','velocity') else '24',sum(abs(val(per[b,k],m)-val(base[b],m))<=.05 for b in B),'x6 analyze')
h=holm(ps+[1]); print('X6 Holm (m=8)',{m:f'{p:.2g}' for m,p in zip(X6,h)})
A('T:1055-1060','X6 metrics with Holm p < 0.001',6,sum(p<.001 for p in h),'x6 analyze')
A('T:1055','X6 phrase development unchanged',5,sum(abs(x)<1e-12 for x in dif['melody.phrase_development']),'x6 analyze')
# ---- X7
OB=[('harmony.chord_tone_ratio',1),('melody.motif_recurrence',1),('rhythm.groove_consistency',1),('arrangement.role_separation',1),('arrangement.register_collisions',-1)]
pool={}
for b in B:
    pool[b]=[([sg*val(an(f'gen/{b}_prose_s{s}'),k) for k,sg in OB],an(f'gen/{b}_prose_s{s}')['composite']['score']) for s in range(1,11)]
frac={};nd={}
for b,cs in pool.items():
    N=[i for i,c in enumerate(cs) if not any(all(p>=q for p,q in zip(o[0],c[0])) and o[0]!=c[0] for o in cs)]
    top=sorted(range(10),key=lambda i:-cs[i][1])[:3]; nd[b]=len(N); frac[b]=len([i for i in N if i not in top])/len(N)
fr=list(frac.values()); A('M:765 T:1102','X7 mean fraction','0.68',st.fmean(fr),'analyze'); A('M:766 T:1103','X7 bootstrap',('0.64','0.71'),boot(fr,st.fmean),'analyze',.01)
A('M:771 T:1101','X7 median non-dominated',8,st.median(nd.values()),'analyze'); A('T:1101','X7 non-dominated range',(5,10),(min(nd.values()),max(nd.values())),'analyze')
A('M:767 T:1116','X7 floor','0.59',st.fmean((n-min(3,n))/n for n in nd.values()),'analyze')
RN=random.Random(5); null=[st.fmean((lambda k:(n-k)/n)(sum(i<n for i in RN.sample(range(10),3))) for n in nd.values()) for _ in range(20000)]
A('M:767 T:1115','X7 random mean','0.700',st.fmean(null),'analyze',.001); A('T:1116','X7 random 95%',('0.663','0.737'),(quant(null,.025),quant(null,.975)),'analyze',.003)
A('T:1116','X7 P(null<=obs)','0.15',st.fmean(x<=st.fmean(fr)+1e-12 for x in null),'analyze',.01)
def dirich(): 
    g=[RN.gammavariate(1,1) for _ in OB]; return [x/sum(g) for x in g]
tc=[];tr=[];te=[]
for cs in pool.values():
    comp=[c[1] for c in cs]; mix=lambda w:[sum(a*b for a,b in zip(w,c[0])) for c in cs]
    te.append(tau_b(comp,mix([1]*5)))
    for _ in range(200):
        a,b2=mix(dirich()),mix(dirich()); tc.append(tau_b(comp,a)); tr.append(tau_b(a,b2))
A('M:769 T:1104','X7 tau composite/random','0.42',st.median(tc),'analyze',.045); A('T:1105','X7 tau below 0.5 %',62,100*st.fmean(x<.5 for x in tc),'analyze',2)
A('M:769 T:1119','X7 tau random/random','0.56',st.median(tr),'analyze',.045); A('T:1119','X7 random/random below 0.5 %',40,100*st.fmean(x<.5 for x in tr),'analyze',2); A('T:1120','X7 tau equal weights','0.47',st.median(te),'analyze')
co={(i,j):[spearman([c[0][i] for c in cs],[c[0][j] for c in cs]) for cs in pool.values()] for i in range(5) for j in range(i+1,5)}
co={k:[x for x in v if x==x] for k,v in co.items()}; print('briefs with a defined rho',{k:len(v) for k,v in co.items()})
md={k:st.median(v) for k,v in co.items()}; A('M:770 T:1106','X7 largest |median rho|','0.22',max(map(abs,md.values())),'analyze'); A('T:1107','X7 chord tone/groove','-0.22',md[0,2],'analyze')
bi={k:boot(v,st.median) for k,v in co.items()}; A('T:1121','X7 chord tone/groove interval',('-0.29','-0.13'),bi[0,2],'analyze',.03)
o=[v for k,v in bi.items() if k!=(0,2)]; A('T:1122','X7 other pairs hull',('-0.36','0.30'),(min(x[0] for x in o),max(x[1] for x in o)),'analyze',.03)
# expected number of non-dominated among n random points in k dimensions
def ndom(n,k):
    H=[1.]*(n+1)
    for _ in range(k-1):
        s=0;G=[0.]
        for i in range(1,n+1): s+=H[i]/i; G.append(s)
        H=G
    return H[n]
A('M:772','expected non-dominated, 10 in 5','8.13',ndom(10,5),'formula'); A('M:955','expected non-dominated, 32 in 5','20.2',ndom(32,5),'formula')
T.save('x17.tsv')
json.dump({'profile':{b:prof[b,1] for b in B},'x6':dif,'x7':frac,'x5':{r['piece']:lost(r)/r['events'] for r in gen},'vel':{b:abs(val(per[b,'velocity'],'rhythm.accent_alignment')-val(base[b],'rhythm.accent_alignment')) for b in B},'prof_all':{f'{b}_{s}':v for (b,s),v in prof.items()}},open('x17.json','w'))
for k,v in sorted(info.items()):
    r=next(r for r in x3 if (r['param'],r['strategy'])==k)['notes_per_bar_by_level']
    print(k,'change',round(v[1],3),'pct',round(100*v[2],1),'in SDs',v[3] and round(v[3],2),'sd per level',[round(st.stdev(x),3) for x in r.values()])
