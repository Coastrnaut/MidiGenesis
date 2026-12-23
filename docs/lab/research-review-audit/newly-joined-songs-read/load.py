import json,csv,sys
csv.field_size_limit(10**9)
TSV="C:/GIT/MidiGenesis-tmp/research-r/u751/newly-joined.tsv"
def songs():
    with open(TSV,encoding='utf8') as f:
        next(f); out=[]
        for l in f:
            a=l.rstrip('\n').split('\t'); out.append(dict(song=a[0],n=int(a[1]),joined=a[2],dir=a[3],rec=a[4]))
    return out
def parts(d):
    P=[];cur=None
    for l in open(d+'stream.jsonl',encoding='utf8'):
        j=json.loads(l)
        if j.get('type')!='assistant': continue
        m=j['message'];t=''.join(c['text'] for c in m['content'] if c['type']=='text')
        if not t: continue
        if P and P[-1][0]==m['id']: P[-1][1]+=t
        else: P.append([m['id'],t])
    return [p[1] for p in P]
