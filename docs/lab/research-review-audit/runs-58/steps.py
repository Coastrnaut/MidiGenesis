import csv,json,hashlib,collections,os
L='C:/GIT/MidiGenesis-tmp/funk/music-work/ledger/'
def pre(p,h):
    b=open(L+p,'rb').read(); d=hashlib.sha256(); out=b''
    for l in b.split(b'\n'):
        l+=b'\n'; d.update(l); out+=l
        if d.hexdigest().startswith(h): return rows(out)
def rows(b):
    import io
    return list(csv.DictReader(io.StringIO(b.decode('utf-8-sig'),newline=''),delimiter='\t'))
allS=rows(open(L+'steps.tsv','rb').read()); print(list(allS[0]))
S=pre('steps.tsv','554d438a'); print('steps at 554d438a',len(S), 'last', S[-1]['utc'] if 'utc' in S[-1] else '')
rk=[r for r in rows(open(L+'revoked.tsv','rb').read())]; print(list(rk[0]),len(rk))
rev=pre('revoked.tsv','a69dfd52'); st=[r['step'] for r in rev]; print('rev',len(rev),len(set(st)),len({s.split('-')[0] for s in st}),[s for s,c in collections.Counter(st).items() if c>1])
for h in ('26eef43d','394a3101','54d101c3'):
    q=[r['step'] for r in pre('revoked.tsv',h)]; print(h,len(q),len(set(q)),len({s.split('-')[0] for s in q}))
s84=[r for r in S if r.get('strict_candidate')=='True']; print('S84',len(s84))
E8="057 075 076 103 133 137 148 169".split()
def d(r):
    p=L+(r['store'] or 'store/%s/%s'%(r['id'],r['step']))+'/step.json'
    if not os.path.exists(p): return None
    j=json.load(open(p,encoding='utf-8')); return (j.get('term_deltas_O') or {}).get('melody.interval_entropy')
f=[r for r in s84 if d(r) is not None and d(r)<-0.2]; print('S84 fails',len(f),'missing',sum(d(r) is None for r in s84))
strict={'057-':1}
revset={r['step'] for r in rk}
seven=[r['step'] for r in f if r['step'] in ('076-s008','103-s006','133-s018','137-s025','148-s006','169-s004') or r['step'].startswith('057')]
print('057 cands',[ (r['step'],d(r)) for r in s84 if r['step'].startswith('057')])
V=rows(open(L+'verdicts.tsv','rb').read()); print(collections.Counter(v['verdict'] for v in V)); 
sp={v['step'] for v in V if v['verdict']=='STRICT-PASS'}; print('strict pass steps',sorted(sp))
print('steps by utc<=2026-12-17T20:11',sum(r['utc']<='2026-12-17T20:11:08Z' for r in allS), 'verdict steps by then',len({v['step'] for v in V if v['utc']<='2026-12-17T20:11:08Z'}))
print('total steps now',len(allS),'verdict steps now',len({v['step'] for v in V}))

print('rows in snapshots',{h:len(pre('steps.tsv',h)) for h in ('f1ecb3c2','328b259a','554d438a')})
non8=[r for r in f if r['step'] not in sp]; print('non-8 fails',len(non8),len({r['id'] for r in non8}),'revoked',sum(r['step'] in {x['step'] for x in rev} for r in non8),'with verdict',[r['step'] for r in non8 if r['step'] in {v['step'] for v in V}])
print('991st row',allS[990]['utc'],allS[990]['step'], 'row 992',allS[991]['utc'])
for s0 in ('017-s011','124-s004','025-s009','163-s008','166-s006'):
    r=[x for x in allS if x['step']==s0][0]; j=json.load(open(L+r['store']+'/step.json',encoding='utf-8')); print(s0,r['chart'],j['term_deltas_O'].get('melody.interval_entropy'),'steps of title',sum(x['id']==s0[:3] for x in allS))
for e in ('057-s005','075-s003','076-s008','103-s006','133-s018','137-s025','148-s006','169-s004'):
    r=[x for x in allS if x['step']==e][0]; print(e,r['chart'],round(d(r),4),r['strict_candidate'],end=' | ')
print()
hi=[r for r in allS if r['chart'] and float(r['chart'])>=90]; print('steps >=90 in the ledger',len(hi),'revoked',sum(r['step'] in {x['step'] for x in rk} for r in hi))
print('utc range last',allS[-1]['utc'])
