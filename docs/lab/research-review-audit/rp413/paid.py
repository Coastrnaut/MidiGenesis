import csv, re
from lib import *
W='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/'
T=Table(); A=T.add; nz=lambda s: float(s)
rep=open(W+'paper/v2/rp031-report-v2.md',encoding='utf-8').read().split('\n')
C={}
for ln in rep:
    m=re.match(r'\| (P0\d\d) \| ([\d.]+) \| ([\d.]+) \| ([\d.]+) \| ([\d.]+) \| ([\d.]+) \| ([\d.]+) \| ([^|]+) \|',ln)
    if m: C[m[1]]=dict(zip(('A','B','C','D','R','C2'),m.groups()[1:7]),var=[x.strip() for x in m[8].split(',')])
P=sorted(C); assert len(P)==30
ok=lambda s:'.' in s     # "0" is a failed cell, "0.000" a song that met nothing
R='rp031-report-v2 T7'
for a,n,med in (('A',13,'0.000'),('B',0,'0.000'),('C',28,'1.000'),('D',23,'1.000'),('R',30,'1.000')):
    A('M:1257-1261',f'{a} briefs with a value',n,sum(ok(C[p][a]) for p in P),R); A('M:1257-1261',f'{a} median, all',med,st.median(nz(C[p][a]) for p in P),R)
    v=[nz(C[p][a]) for p in P if ok(C[p][a])]
    if v: A('M:1257-1261',f'{a} median, with a value','1.000',st.median(v),R)
raw={}
for b,sh,iv,w,p,tie,pl in (('A','0.500',('0.100','0.500'),157,'0.0003',12,'M:1272'),('D','0.000',('0.000','0.500'),'40.5','0.1172',20,'M:32 M:97 M:1281'),('B','1.000',('0.600','1.000'),351,None,4,'M:1301')):
    d=[round(nz(C[q]['C'])-nz(C[q][b]),12) for q in P]; s=signed_rank(d); raw[b]=s[0]
    A(pl,f'C-{b} shift',sh,hl(d),R); A(pl,f'C-{b} interval',iv,boot(d,hl,4000),R,.1); A(pl,f'C-{b} W+',w,s[3],R)
    if p: A(pl,f'C-{b} p',p,s[0],R)
    A(pl,f'C-{b} without a difference',tie,30-s[4],R); print('C-',b,'p',s[0],'two-sided',s[2],'higher/lower/same',sum(x>0 for x in d),sum(x<0 for x in d),sum(x==0 for x in d))
    q=[p for p in P if ok(C[p]['C']) and ok(C[p][b])]
    if q:
        e=[nz(C[x]['C'])-nz(C[x][b]) for x in q]; z=signed_rank(e); A(pl,f'C-{b} pairs with both',{'A':11,'D':22}[b],len(q),R); A(pl,f'C-{b} both, shift','0.000',hl(e),R); A(pl,f'C-{b} both, p',{'A':'1.0000','D':'0.9375'}[b],z[0],R); A(pl,f'C-{b} both, interval',('0.000','0.000'),boot(e,hl,4000),R,.1); print('   both: n',len(q),'differ',z[4])
    if b=='D':
        # replace each D value above 0 by 0 in turn
        ps=[]
        for x in P:
            if nz(C[x]['D'])>0:
                f=[round(nz(C[y]['C'])-(0 if y==x else nz(C[y]['D'])),12) for y in P]; ps.append(signed_rank(f)[0])
        A('M:1297','C-D p if one more D were 0',('0.049','0.090'),(min(ps),max(ps)),R)
h=holm([raw['A'],raw['D'],raw['B']]); A('M:1272','C-A Holm','0.0006',h[0],R); A('M:32 M:98 M:1281','C-D Holm','0.1172',h[1],R)
A('M:1245','C-A two-sided','0.0006',signed_rank([nz(C[q]['C'])-nz(C[q]['A']) for q in P])[2],R); A('M:1245','C-D two-sided','0.2344',signed_rank([nz(C[q]['C'])-nz(C[q]['D']) for q in P])[2],R)
d=[nz(C[q]['C2'])-nz(C[q]['C']) for q in P]; A('M:1313','C2-C median','0.000',st.median(d),R); A('M:1313','C2-C range',('-1.000','1.000'),(min(d),max(d)),R); A('M:1313','C2/C valid in one only',4,sum(ok(C[q]['C2'])!=ok(C[q]['C']) for q in P),R)
v=[[nz(x) for x in C[q]['var']] for q in P]; A('M:1316','A, median range','1.000',st.median(max(x)-min(x) for x in v),R); A('M:1316','A, median SD','0.500',st.median(st.stdev(x) for x in v),R); A('M:1316','A, some valid some not',23,sum(len({ok(x) for x in C[q]['var']})==2 for q in P),R)
# supplement
S={}
for ln in open(W+'research-review-audit/rp-paid-items.md',encoding='utf-8'):
    m=re.match(r'\| (P0\d\d) \|'+r' ([\d.n/a]+) \|'*7,ln)
    if m: S[m[1]]=m.groups()[1:]
assert len(S)==30
for i,(nm,n,med,lo,one) in enumerate((('R-2 low',6,'0.000','0.600',5),('R-2 high',17,'0.500','0.000',15),('R-3',29,'1.000','0.000',24),('R-4 low',19,'1.000','1.000',19),('R-4 high',30,'1.000','0.000',24),('R-5',20,'1.000','1.000',20),('R-6',14,'1.000','0.400',13))):
    x=[S[p][i] for p in P if S[p][i]!='n/a']; w='M:1325-1331'; q='rp-paid-items 2.2'; vv=[float(y) for y in x if ok(y)]
    A(w,nm+' with a value',n,len(vv),q); A(w,nm+' median all',med,st.median(map(float,x)),q); A(w,nm+' median with a value','1.000',st.median(vv),q); A(w,nm+' lowest',lo,min(vv),q); A(w,nm+' at 1',one,sum(y==1 for y in vv),q)
g=[[nz(C[p]['C']),nz(C[p]['C2']),nz(S[p][2])] for p in P]; r=[max(x)-min(x) for x in g]; A('M:1334','C three samples, median range','0.000',st.median(r),q); A('M:1334','C three samples differ',9,sum(x>0 for x in r),q)
A('M:1334','D two draws differ',11,sum(nz(C[p]['D'])!=nz(S[p][5]) for p in P),q)
# paired bench and O lines, from the committed cell list
csv.field_size_limit(10**9); rows=list(csv.DictReader(open(W+'claude-code-arm/paired/cell-inventory.tsv',encoding='utf-8'),delimiter='\t'))
def arm(lines,a=None): return {(r['line'] if len(lines)>1 and not lines[0].startswith('T1b') else '',r['prompt_id'],r['seed']):r['status']=='ok' for r in rows if r['line'] in lines and (a is None or r['arm']==a)}
def show(nm,X,Y,est,m10,m8,pl,both=None,bb=None):
    X={k[1:]:v for k,v in X.items()} if nm in('O-F',) else X; Y={k[1:]:v for k,v in Y.items()} if nm in('O-F',) else Y
    assert set(X)==set(Y),(nm,len(X),len(Y),len(set(X)&set(Y))); t=[0]*4
    for k in X: t[0 if X[k] and Y[k] else 1 if X[k] else 2 if Y[k] else 3]+=1
    q='cell-inventory.tsv'; A(pl,nm+' difference',est,newcombe(*t,z=Z90)[0],q)
    if m10: A(pl,nm+' method 10',m10,newcombe(*t,z=Z90)[1:],q)
    if m8: A(pl,nm+' method 8',m8,newcombe(*t,z=Z90,method=8)[1:],q)
    if both: A(pl,nm+' first',both[0],t[0]+t[1],q); A(pl,nm+' second',both[1],t[0]+t[2],q)
    br=defaultdict(list)
    for k in X: br[k[-2]].append(X[k]-Y[k])
    G=list(br.values()); b=boot(G,lambda g:sum(map(sum,g))/sum(map(len,g)),6000,lo=.05,hi=.95)
    if bb: A(pl,nm+' over briefs',bb,b,q,.013)
    print(nm,t,'over briefs',len(G),[round(x,3) for x in b])
to,di='claude-tools','claude-direct-mgl'
show('T1',arm(['T1'],to),arm(['T1'],di),'0.317',('0.203','0.423'),('0.207','0.420'),'M:1481',(54,35))
show('RR-1',arm(['RR-1'],to),arm(['RR-1'],di),'0.300',('0.158','0.426'),('0.158','0.426'),'M:1485',(49,31))
show('P3',arm(['P3'],to),arm(['P3'],di),'0.333',('0.239','0.419'),('0.240','0.418'),'M:1487',(100,60))
show('T1b medium',arm(['T1b-L2','T1b-L3']),arm(['T1b-L1','T1b-L4']),'0.133',('0.062','0.222'),('0.062','0.222'),'M:1482',(60,52))
show('T1b high',arm(['T1b-L6']),arm(['T1b-L5']),'0.267',('0.118','0.416'),('0.135','0.411'),'M:1482',(29,21))
show('T1+RR-1',arm(['T1','RR-1'],to),arm(['T1','RR-1'],di),'0.308',('0.218','0.392'),None,'M:1501',None,('0.208','0.408'))
show('RR-1+P3',arm(['RR-1','P3'],to),arm(['RR-1','P3'],di),'0.322',('0.244','0.395'),None,'M:1502',None,('0.228','0.417'))
show('O-F',arm(['O'],'aisong-O'),arm(['M3']),'0.100',('-0.022','0.222'),('-0.015','0.215'),'M:1488',(33,29))
show('O-Omin',arm(['O'],'aisong-O'),arm(['O'],'aisong-Omin'),'0.025',('-0.094','0.144'),('-0.087','0.138'),'M:1488',(33,32))
show('P2',arm(['P2'],'aisong-O'),arm(['P2'],'aisong-Omin'),'-0.067',('-0.157','0.025'),('-0.154','0.023'),'M:1489',(44,49))
show('O+P2',arm(['O','P2'],'aisong-O'),arm(['O','P2'],'aisong-Omin'),'-0.035',('-0.106','0.036'),None,'M:1511')
# T2
b=jload(W+'research-review-audit/agents-1210b/t2-result/t2-analysis.json')['per_block']
for k,e,iv in (('tokens','0.451',('0.320','0.582')),('turns_h','1.083',('0.500','1.833')),('turns_approved','-0.083',('-1.000','0.833'))):
    x=[y[k] for y in b if y[k] is not None]; A('M:1484','T2 '+k,e,st.fmean(x),'t2-analysis.json per_block'); A('M:1484','T2 '+k+' interval',iv,boot(x,st.fmean,lo=.05,hi=.95),'t2-analysis.json per_block',.09); print('T2',k,[round(y,3) for y in x])
# costs per accepted plan
for nm,c,n,p in (('A','3.567320',13,'0.274'),('C','16.954140',28,'0.606'),('D','20.593260',59,'0.349'),('C2','16.138848',26,'0.621'),('var-A','10.786708',44,'0.245'),('R-2 low','2.529672',6,'0.422'),('R-2 high','4.090120',17,'0.241'),('R-3','16.867320',29,'0.582'),('R-4 low','9.113324',19,'0.480'),('R-4 high','19.240020',30,'0.641'),('R-5','20.195320',43,'0.470'),('R-6','8.354504',14,'0.597')): A('M:1059-1072',nm+' USD per plan',p,float(c)/n,'printed cost and count')
A('M:1031','RP-031 plus supplement accepted',328,13+28+59+26+44+23+29+49+43+14,'printed'); A('M:1031','failed',736,17+30+2+241+4+46+89+37+1+11+257+1,'printed')
A('M:1058','RP-031 cost','71.075888',3.567320+3.035612+16.954140+20.593260+16.138848+10.786708,'printed'); A('M:1059','supplement cost','88.974656',8.584376+2.529672+4.090120+16.867320+9.113324+19.240020+20.195320+8.354504,'printed')
A('M:1055','cut role answers',462,90+85+88+2+149+48,'printed')
A('M:1523','sum of rows','638.97',27.88+74.56+27.88+19.33+87.18+4.04+57.30+48.68+76.15+13.60+58.44+140.13+3.80,'printed',.02); A('M:1523','sum booked','4.76',4.20+.44+.12,'printed')
# later checks
A('M:1653','relative key 4/26','0.154',4/26,'counts'); A('M:1653','4/26 interval (Wilson)',('0.044','0.349'),wilson(4,26),'counts')
def cp(k,n):
    F=lambda p,a,b: sum(math.comb(n,i)*p**i*(1-p)**(n-i) for i in range(a,b+1))
    def s(f):
        lo,hi=0.,1.
        for _ in range(60): m=(lo+hi)/2; lo,hi=(m,hi) if f(m) else (lo,m)
        return lo
    return s(lambda p:F(p,k,n)<.025), s(lambda p:F(p,0,k)>.025)
A('M:1653','4/26 interval (exact)',('0.044','0.349'),cp(4,26),'counts'); A('T:1835','22/26 interval (exact)',('0.651','0.956'),cp(22,26),'counts')
for D_,w_,pl in (('0.07','0.10','M:2231'),('0.43','0.26','M:2231'),('0.02','0.05','M:2237'),('0.13','0.14','M:2237')): A(pl,f'width at D {D_}',w_,2*Z*math.sqrt(float(D_)/100),'formula')
T.save('paid.tsv')
