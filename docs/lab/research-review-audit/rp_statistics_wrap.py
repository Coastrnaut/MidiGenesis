"""Brief-level intervals for the paired bench and O studies (RP-414; results in rp-statistics-wrap.md).

Run from the repository root: python -I docs/lab/research-review-audit/rp_statistics_wrap.py
Reads the committed cell inventory and, for output hashes and status only, the cells files of the read-only results
repository. For each comparison it prints the pair table (both, first only, second only, neither), the cell-level
method-10 interval, a bootstrap over briefs, a t interval over brief means, and how many pairs have the same MIDI hash.
"""
import csv,json,random,statistics as st,sys,collections
sys.path.insert(0,'docs/lab/research-review-audit/agents-1210b/b31')
from newcombe import paired_interval
csv.field_size_limit(10**9)
OUT='C:/GIT/MidiGenesis-out/'
rows=[r for r in csv.DictReader(open('docs/lab/claude-code-arm/paired/cell-inventory.tsv',encoding='utf8'),delimiter='\t')]
print(sorted({r['line'] for r in rows if r['line'].startswith('T1b')}))
cache={}
def cell(r):
    f,_,n=r['cells_file:line'].rpartition(':')
    assert 'holdout' not in f.lower()
    if f not in cache: cache[f]=open(OUT+f,encoding='utf8').read().splitlines()
    j=json.loads(cache[f][int(n)-1]); return j.get('mgl_sha256') or '',j.get('midi_sha256') or '',j.get('status'),j['prompt'],j['arm'],j['seed']
def arm(line,a=None,bench=True):
    d={}
    for r in rows:
        if r['line'] in line and (a is None or r['arm']==a):
            h=('','')
            if bench:
                c=cell(r); assert (c[2]=='ok')==(r['status']=='ok') and c[3]==r['prompt_id'] and str(c[5])==r['seed'],(r,c)
                h=c[:2]
            k=(r['prompt_id'],r['seed']); assert k not in d,k
            d[k]=(r['status']=='ok',)+h
    return d
def boot(m,B=10000,seed=20261222):
    rg=random.Random(seed); K=list(m.values()); n=len(K); x=[]
    for _ in range(B):
        s=[K[rg.randrange(n)] for _ in range(n)]
        x.append(sum(sum(c) for c in s)/sum(len(c) for c in s))
    x.sort(); return x[int(.05*B)],x[int(.95*B)-1]
T90={29:1.699127,19:1.729133,74:1.665707,94:1.661226}
def show(name,A,B):
    ks=sorted(set(A)&set(B)); assert len(ks)==len(A)==len(B),(name,len(A),len(B),len(ks))
    t=[0]*4; m=collections.defaultdict(list); same=0; both=0
    for k in ks:
        a,b=A[k],B[k]; t[0 if a[0] and b[0] else 1 if a[0] else 2 if b[0] else 3]+=1
        m[k[0]].append(int(a[0])-int(b[0]))
        if a[2] and b[2]: both+=1; same+=a[2]==b[2]
    iv=paired_interval(*t,level=.90,method=10)
    n=len(m); est=sum(map(sum,m.values()))/len(ks)
    lo,hi=boot(m)
    means=[sum(v)/len(v) for v in m.values()]; se=st.stdev(means)/n**.5; tq=T90[n-1]
    pos=sum(x>0 for x in means); neg=sum(x<0 for x in means)
    da=len({v[2] for v in A.values() if v[2]}); na=sum(1 for v in A.values() if v[2]); db=len({v[2] for v in B.values() if v[2]}); nb=sum(1 for v in B.values() if v[2])
    print(f"{name}: pairs {len(ks)} table {t} est {est:+.4f} cell m10 {iv['lower']:.4f}..{iv['upper']:.4f} | briefs {n} boot {lo:.4f}..{hi:.4f} t {st.mean(means)-tq*se:.4f}..{st.mean(means)+tq*se:.4f} pos/neg/0 {pos}/{neg}/{n-pos-neg} | same midi {same}/{both} distinct {da}/{na} {db}/{nb}")
def u(*d):
    o={}
    for x in d:
        assert not set(o)&set(x); o.update(x)
    return o
T,D='claude-tools','claude-direct-mgl'
S=lambda l:(arm([l],T),arm([l],D))
t1,rr,p3=S('T1'),S('RR-1'),S('P3')
show('T1',*t1);show('RR-1',*rr);show('P3',*p3)
show('T1+RR-1',u(t1[0],rr[0]),u(t1[1],rr[1])); show('RR-1+P3',u(rr[0],p3[0]),u(rr[1],p3[1])); show('T1+RR-1+P3',u(t1[0],rr[0],p3[0]),u(t1[1],rr[1],p3[1]))
L=lambda *n:arm(['T1b-'+x for x in n])
show('T1b medium 12-6',L('L2','L3'),L('L1','L4')); show('T1b high 12-6',L('L6'),L('L5'))
F=arm(['M3'],bench=False);O=arm(['O'],'aisong-O',False);Om=arm(['O'],'aisong-Omin',False)
p2=[arm(['P2'],x,False) for x in('aisong-O','aisong-Omin')]
show('O-F',O,F);show('O-Omin',O,Om);show('P2',*p2);show('O+P2',u(O,p2[0]),u(Om,p2[1]))
