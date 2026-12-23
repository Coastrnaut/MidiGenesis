import csv
from lib import *
from collections import Counter
C=Counter(); left=[]
for s in ('x17','x8','more','rc1','paid','posthoc'):
    for r in csv.DictReader(open(s+'.tsv',encoding='utf-8'),delimiter='\t'):
        if r['verdict']=='DIFFERS': continue
        p=r['printed'].replace(',','').replace('+',''); e=p.lower().split('e'); d=len(e[0].split('.')[1]) if '.' in e[0] else 0
        for sg in (1,-1):
            q=f'{float(e[0])+sg*10**-d:.{d}f}'+('e'+e[1] if len(e)>1 else ''); T=Table(); T.add('','',q,float(r['recomputed']),'',.01 if r['rule']=='bootstrap' else None); C[r['rule'],T.rows[0][-1]]+=1
            if r['rule']=='exact' and T.rows[0][-1]!='DIFFERS': left.append((r['what'],p,q,r['recomputed']))
print(dict(C),left[:9])
