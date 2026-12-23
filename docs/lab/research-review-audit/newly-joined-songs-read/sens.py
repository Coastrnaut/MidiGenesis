from real import ab,S;from lint import lint
import re,json,hashlib,os
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
def norm(o): return Counter(re.sub(r'\(first \d+\)','',m) for i,m in o)
def fl(t):
    try: return norm(lint(t)[0])
    except Exception as e: return Counter({'crash':1})
def one(n):
    A,B=ab(n);b=fl(A+B);L=(A+B).split('\n');c=A.count('\n');col=len(A)-(A.rfind('\n')+1)
    ln=[0,0];missed=[]
    for i in range(max(0,c-12),min(len(L),c+13)):
        if not L[i].strip() or L[i].lstrip()[0]=='#': continue
        ln[1]+=1
        if fl('\n'.join(L[:i]+L[i+1:]))-b: ln[0]+=1
        else: missed.append(L[i].split()[0] if not L[i][0].isdigit() else 'bars')
    ch=[0,0]
    for t in range(3,241,6):
        for X in (A+B[t:],A[:-t]+B):
            ch[1]+=1
            if fl(X)-b: ch[0]+=1
    J=A+B
    r=os.path.dirname(S[n]['joined'])+'/record.json';sh=json.load(open(r,encoding='utf8'))['joined']['sha256']==hashlib.sha256(open(S[n]['joined'],'rb').read()).hexdigest()
    kind=L[c].split()[0] if L[c].strip() else 'empty'
    return n,c+1,len(L),col,kind,ln,ch,missed,sh,L[c][:60]
if __name__=='__main__':
    with ProcessPoolExecutor(4) as p: R=list(p.map(one,list(S)))
    json.dump(R,open('sens.json','w'))
    for r in R: print(*r[:7],r[8])
    print('lines',sum(r[5][0] for r in R),sum(r[5][1] for r in R),'chars',sum(r[6][0] for r in R),sum(r[6][1] for r in R),'sha ok',sum(r[8] for r in R))
    m=Counter(x for r in R for x in r[7]);print(m.most_common(25))
