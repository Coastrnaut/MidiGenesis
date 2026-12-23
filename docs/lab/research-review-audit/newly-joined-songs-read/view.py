from lint import lint
import re
def show(label,A,B,K=12,near=30,clip=190,plan=False):
    J=A+B;L=J.split('\n');c=A.count('\n') # index of line holding cut
    col=len(A)-(A.rfind('\n')+1)
    o,pats,secs,used=lint(J)
    print('=====',label,'cut in line',c+1,'of',len(L),'col',col)
    for i in range(max(0,c-K),min(len(L),c+K+1)):
        s=L[i]
        if i==c: s=s[:col]+'<<CUT>>'+s[col:]
        if len(s)>clip and i!=c: s=s[:clip]+'…'
        print('%d %s'%(i+1,s))
    for i,m in o:
        if i==0 or abs(i-c-1)<=near: (None if re.match('span',m) else print('   ~',i,m[:330]))
    far=[x for x in o if x[0] and abs(x[0]-c-1)>near and re.search('NOT DEFINED|never used|undefined|twice in a|defined twice|beyond|empty|covered',x[1])]
    for i,m in far[:12]: print('   far',i,m[:200])
    return o
_show=show
def show(label,A,B,**k):
    o=_show(label,A,B,**k)
    J=A+B;c=A.count('\n')+1;_,pats,secs,used=lint(J)
    P=sorted(pats.values(),key=lambda p:p['line']);
    idx=[i for i,p in enumerate(P) if c-16<=p['line']<=c+14]
    if idx: 
        for p in P[max(0,idx[0]-1):idx[-1]+1]:
            print('   def %d %s %s bars=%d rows=%d lanes=%s %s | used %s'%(p['line'],p['name'],p['rest'][:30],p['bars'],p['rows'],','.join(p['lanes']),','.join(p.get('ops',[])),'; '.join('%s %d-%d'%(u[3],u[1],u[2]) for u in used.get(p['name'],[]))[:260]))
    if secs and secs[0]['line']<=c+14:
        for x in secs: 
            print('   sec',x['line'],x['name'],x['bars'],end=';')
        print()
    return o
