"""E44: how large was the calculation that hit the 900 s limit? Counts metric pairs from the recorded values."""
import json
import sys
b=sys.argv[1]+"/"
R=[r for r in json.load(open(b+'realisations.json',encoding='utf8')) if r['status']=='observed']
cols=sorted({k for r in R for k in r['values']}); n=len(R)
have={c:sum(isinstance(r['values'].get(c),(int,float)) for r in R) for c in cols}
full=[c for c in cols if have[c]==n]; part=[c for c in cols if n>have[c]>=n*0.8]
print('rows',n,'metrics',len(cols),'complete',len(full),'with gaps',len(part)); f,p=len(full),len(part)
print('pairs fast',f*(f-1)//2,'pairs slow (tree walk, sort, rank)',p*f+p*(p-1)//2,'times 10000 resamples + 1000 shuffles')
