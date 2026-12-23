import csv,json,glob,collections,io,os
B='C:/GIT/MidiGenesis-tmp/'
rd=lambda p:list(csv.DictReader(open(B+p,encoding='utf-8-sig',newline=''),delimiter='\t'))
C={r['id']:r for r in rd('f1-corpus/check-400.tsv')}
rec=['002','005','010','011','012','013','014','112','129']
print('recalled accepted',sum(C['industrial-'+i]['raw_accepted']=='yes' for i in rec),'-> P-373 =',382-sum(C['industrial-'+i]['raw_accepted']=='yes' for i in rec))
join="032 035 043 052 073 075 079 088 101 117 118 125 129 158 171 184 185 191".split()
print('joined rejected',[i for i in join if C['industrial-'+i]['raw_accepted']!='yes'],'rejected industrial',[k for k,r in C.items() if r['raw_accepted']!='yes'])
sc=[r for k,r in C.items() if r['dialect']=='funk' or r['group']!='industrial-001-014']
print('accepted among the 386 scanned',sum(r['raw_accepted']=='yes' for r in sc),'of',len(sc))
P=rd('research-r/r5codex/a-per-chart.tsv'); F=[r for r in P if r['origin']=='LLM first reply']
for g in ('funk','industrial'):
    x=[r for r in F if r['dialect']==g]; print(g,len(x),sum(int(r['dropped'])>0 for r in x),sum(int(r['written']) for r in x),sum(int(r['placed']) for r in x),sum(int(r['dropped']) for r in x))
acc=[r for r in F if C[r['chart'] if r['chart'] in C else r['chart']]['raw_accepted']=='yes'] if F[0]['chart'] in C else None
if acc: print('in accepted charts: charts with loss',sum(int(r['dropped'])>0 for r in acc),'lines',sum(int(r['dropped']) for r in acc),'of',sum(int(r['written']) for r in acc),'n',len(acc))
L='funk/music-work/ledger/'
V=rd(L+'verdicts.tsv'); S=rd(L+'steps.tsv')
s84=[r for r in S[:987] if r['strict_candidate']=='True']
sp={v['step'] for v in V if v['verdict']=='STRICT-PASS'}
d=lambda r:json.load(open(B+L+r['store']+'/step.json',encoding='utf-8'))['term_deltas_O'].get('melody.interval_entropy')
n70=[r['step'] for r in s84 if d(r)<-0.2 and r['step'] not in sp]
first={}
for v in V: first.setdefault(v['step'],(v['utc'],v['tool'],v['verdict']))
w=[(first[s][0],s)+first[s][1:] for s in n70 if s in first]; w.sort(); print(len(n70),'have a verdict row now',len(w),'earliest',w[:4],'by 20:11:08Z',sum(x[0]<='2026-12-17T20:11:08Z' for x in w)); print(collections.Counter(x[3] for x in w))
one=0;tot=0;ex=None
for f in glob.glob(B+'research-r/epre/c16/*.json'):
    j=json.load(open(f,encoding='utf-8')); r=j['range_report']; ex=ex or r; tot+=1
    s=r.get('composite',r.get('score')); s=s.get('score') if isinstance(s,dict) else s; one+= s is not None and abs(s-1)<1e-12
print('c16',tot,one, str(ex)[:300])
fb=json.load(open(B+'industrial/cli/fix-bends.json')); print('bends',type(fb),len(fb))
