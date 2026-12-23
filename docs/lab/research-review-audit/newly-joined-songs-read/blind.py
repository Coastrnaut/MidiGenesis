from load import *;from view import show
import random,json
S=songs();rng=random.Random(84);pick=rng.sample(range(60),12);dam=set(rng.sample(range(12),6));key=[];out=[]
for k,p in enumerate(pick):
    P=parts(S[p]['dir']);J=open(S[p]['joined'],encoding='utf8').read()
    cut=len(P[0]) if J.startswith(P[0]+P[1][:5]) else len(P[0])+1
    A,B=J[:cut],J[cut:];e=dict(label='B%02d'%(k+1),song=S[p]['song'],damaged=k in dam)
    if k in dam:
        L=J.split('\n');c=A.count('\n');cand=[i for i in range(max(0,c-12),min(len(L),c+13)) if L[i].strip() and not L[i].lstrip().startswith('#')]
        i=rng.choice(cand);st=sum(len(x)+1 for x in L[:i]);en=st+len(L[i])+1
        J2=J[:st]+J[en:]
        ncut=cut if cut<=st else (st if cut<en else cut-(en-st))
        A,B=J2[:ncut],J2[ncut:];e.update(line=i+1,text=L[i],offset=i-c)
    key.append(e);out.append((e['label'],A,B))
json.dump(key,open('KEY-do-not-open.json','w',encoding='utf8'),indent=1)
json.dump(out,open('blind.json','w',encoding='utf8'))
