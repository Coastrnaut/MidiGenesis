import csv,collections,json
B='C:/GIT/MidiGenesis-tmp/research-r/'
csv.field_size_limit(10**9)
def rd(p):
    L=open(p,'rb').read().decode('utf-8').split('\n'); h=L[0].rstrip('\r').split('\t')
    return [dict(zip(h,(l.rstrip('\r').split('\t')+['']*len(h))[:len(h)])) for l in L[1:] if l.strip()]
R=rd(B+'r7/results-primary.tsv')
S=rd(B+'r7/results-secondary.tsv')
T=0.0606
for name,rows,n in (('primary',R,200),('secondary',S,56)):
    print(name,len(rows),len({r['id'] for r in rows}))
    for op in sorted({r['op'] for r in rows}):
        rr=[r for r in rows if r['op']==op]
        ok=[r for r in rr if r['status']=='ok']
        up=lambda r: float(r['d_chart'])>T
        ps=[100*sum(up(r) for r in ok if r['seed']==s)/n for s in '12345']
        fail=[sum(r['status']!='ok' for r in rr if r['seed']==s) for s in '12345']
        worst=[round(100*(f)/n+p,1) for p,f in zip(ps,fail)]
        g=sum('range' in (r['error'] or '').lower() for r in rr if r['status']!='ok')
        t=sum('overlap' in (r['error'] or '').lower() for r in rr if r['status']!='ok')
        print(op,len(rr),[round(p,1) for p in ps],'fail',len(rr)-len(ok),fail,'worst',worst,'rangeerr',g,'takeoverlap',t,'rg7',sum(r['rg7_pass']=='True' for r in ok),'harm',sum(r['harmony_pass']=='True' for r in ok),'d>0',sum(float(r['d_chart'])>0 for r in ok),'>T',sum(up(r) for r in ok))
        if name=='primary' and op in('C1','C3'):
            c=collections.Counter()
            for r in ok:
                if up(r):
                    for k,v in json.loads(r['term_deltas'] or '{}').items():
                        if float(v)>0:c[k]+=1
            print('   terms up among risers',c.most_common(5))
f7=[r for r in R if r['op']=='C7' and r['status']!='ok']; print('C7 failing titles per seed',[len({r['id'] for r in f7 if r['seed']==s}) for s in '12345'])
allT=[r for r in R+S if r['status']!='ok' and 'overlap' in (r['error'] or '').lower()]
print('overlap refusals',collections.Counter((r['set'],r['op']) for r in allT))
