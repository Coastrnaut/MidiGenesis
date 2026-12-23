import re
from collections import Counter,defaultdict
from fractions import Fraction as F
INS=set('SAX BONE TPT SOLO LEAD STR VOX EP CLAV ORGAN TALK GTS GTL BASS VIBES KICK SNARE HAT KIT CYM PERC TOM TOMS CLAP SYNB SYNPAD CONGA ALL PIANO STRINGS GTR BELL BRASS SYN FLUTE'.split())
def fl(x): return float(x)
def expand(s):
    # (xg.)x4 repeats
    while True:
        m=re.search(r'\(([^()]*)\)x(\d+)',s)
        if not m: return s
        s=s[:m.start()]+m.group(1)*int(m.group(2))+s[m.end():]
def mrow(l,bar):
    body=l[1:]
    body=re.sub(r'\[[^\]]*\]','CH',body)
    for m in [1]:
        while True:
            m=re.search(r'\(([^()]*)\)x(\d+)',body)
            if not m: break
            body=body[:m.start()]+(' '+m.group(1)+' ')*int(m.group(2))+body[m.end():]
    segs=[];tot=0;n=0;r=0;pend=False;bad=[]
    for seg in body.split('|'):
        t=0
        for k in seg.split():
            if k[0]=='@': continue
            if re.fullmatch(r'\d+(\.\d+)?',k):
                if pend: t+=float(k); pend=False
                else: bad.append(k)
            else:
                if pend: bad.append('nolen')
                pend=True
                if k=='r': r+=1
                else: n+=1
        segs.append(round(t,3))
    if pend: bad.append('nolen-end')
    return segs,n,r,bad
DR=re.compile(r'^(kick2?|hat|snare|open|pedal|conga\w*|ride\w*|crash2?|tamb|sidestick|tom\d|shaker|clap|rim|cowbell|splash|bongo\w*|block\w*|guiro\w*|cabasa|timbale\w*|triopen|tri|agogo\w*|china)\s')
def lint(text):
    L=text.split('\n');out=[]
    bar=16
    for l in L:
        m=re.match(r'METRE (\d+)/(\d+)',l)
        if m: bar=int(m[1])*16//int(m[2])*(1)
    met=[l for l in L if l.startswith('METRE')]
    if met and met[0].split()[1]=='12/8': bar=24
    if met and met[0].split()[1]=='6/8': bar=12
    pats={};cur=None;sec=None;secs=[];used=defaultdict(list);instrs={}
    for i,l in enumerate(L,1):
        s=l.split('#')[0].rstrip() if not re.search(r'[A-G]#',l) else re.sub(r'\s#\s.*','',l).rstrip()
        if l.lstrip().startswith('#') or not s.strip(): continue
        m=re.match(r'PAT (\S+)\s*(.*)',s)
        if m:
            cur=dict(name=m[1],line=i,rest=m[2],bars=0,rows=0,lanes=[],barnos=[],base=None)
            if m[1] in pats: out.append((i,'pattern defined twice: %s (first %d)'%(m[1],pats[m[1]]['line'])))
            b=re.match(r'=\s*(\S+)',m[2])
            if b:
                cur['base']=b[1]
                if b[1] not in pats: out.append((i,'copy of undefined %s'%b[1]))
                else: cur['bars']=pats[b[1]]['bars'];cur['lanes']=list(pats[b[1]]['lanes'])
            pats[m[1]]=cur;sec=None;continue
        m=re.match(r'SECTION "([^"]*)"\s*(.*)',s)
        if m:
            b=re.search(r'bars=(\d+)',m[2]);sec=dict(name=m[1],line=i,bars=int(b[1]) if b else None,pl=[]);secs.append(sec);cur=None;continue
        if sec is not None and re.match(r'\s*\d',s):
            m=re.match(r'\s*(\d+)(?::\S+)?(?:-(\d+)(?::\S+)?)?\s+(.*)',s)
            if not m: out.append((i,'odd section line: '+s[:60]));continue
            a=int(m[1]);b=int(m[2] or m[1])
            if sec['bars'] and b>sec['bars']: out.append((i,'bars %d-%d beyond section %s bars=%d'%(a,b,sec['name'],sec['bars'])))
            if b<a and ':' not in s: out.append((i,'reversed range'))
            for p in m[3].split(','):
                w=p.split()
                if not w: out.append((i,'empty name'));continue
                if ':' in s.split()[0] or w[0]=='mute': continue
                used[w[0]].append((i,a,b,sec['name']));sec['pl'].append((a,b,w[0],i))
            continue
        if cur is None: continue
        t=s.split()[0]
        if t=='BAR':
            n=int(s.split()[1]) if len(s.split())>1 and s.split()[1].isdigit() else None
            if n is None: out.append((i,'BAR without number'));continue
            if n in cur['barnos']: out.append((i,'BAR %d twice in %s'%(n,cur['name'])))
            elif cur['barnos'] and n!=cur['barnos'][-1]+1 and not cur['base']: out.append((i,'BAR order %s then %d in %s'%(cur['barnos'],n,cur['name'])))
            elif not cur['barnos'] and n!=1 and not cur['base'] and not cur['lanes']and not cur['rows']: out.append((i,'first BAR is %d in %s'%(n,cur['name'])))
            cur['barnos'].append(n);cur['lanes']=[] if not cur['base'] else cur['lanes'];cur['bars']=max(cur['bars'],n);cur['lastbar']=i
        elif t=='BARS': cur['bars']=max(cur['bars'],int(s.split()[1]))
        elif t=='M':
            segs,n,r,bad=mrow(s,bar);tot=round(sum(segs),3)
            if bad: out.append((i,'M row odd tokens %s'%bad[:4]))
            if abs(tot%bar)>0.02 and abs(tot%bar-bar)>0.02: out.append((i,'M row sums %s (bar %d) segs %s in %s'%(tot,bar,segs,cur['name'])))
            elif len(segs)>1 and any(abs(x%bar)>0.02 for x in segs): out.append((i,'M row bars uneven %s in %s'%(segs,cur['name'])))
            cur['rows']+=1;cur['mb']=cur.get('mb',0)+tot/bar
            if not cur['base']: cur['bars']=max(cur['bars'],round(cur['mb']))
        elif t=='G' or DR.match(s+' '):
            g=s[len(t):].split(' : ')
            ch=re.sub(r'\s*:.*','',s[len(t):]) if t=='G' else s[len(t):]
            segs=[len(re.sub(r'\s','',expand(x))) for x in ch.split('|')]
            tot=sum(segs)
            if tot%bar: out.append((i,'%s row %d steps (bar %d) segs %s in %s'%(t,tot,bar,segs,cur['name'])))
            elif len(segs)>1 and any(x%bar for x in segs): out.append((i,'%s row bars uneven %s in %s'%(t,segs,cur['name'])))
            if t=='G':
                on=len(re.findall(r'[a-zA-Z]',expand(ch)))
                if ':' in s:
                    nn=len(re.sub(r'\[[^\]]*\]','CH',s.split(':',1)[1]).split())
                    if nn and nn>1 and on!=nn: out.append((i,'G row %d onsets, %d names in %s'%(on,nn,cur['name'])))
                cur['gb']=cur.get('gb',0)+tot/bar
                if not cur['base']:cur['bars']=max(cur['bars'],round(cur['gb']))
            else:
                if t in cur['lanes'] and not cur['base']: out.append((i,'%s row twice in %s'%(t,cur['name'])))
                cur['lanes'].append(t);cur.setdefault('lb',{})[t]=tot/bar
                if not cur['base']:cur['bars']=max(cur['bars'],round(tot/bar))
            cur['rows']+=1
        elif t=='N':
            cur['rows']+=1;cur['lastN']=i
            pos=[float(x.split(':')[0]) for x in s.split()[1:] if re.match(r'[\d.]+:',x)]
            if pos!=sorted(pos): out.append((i,'N positions not rising in %s'%cur['name']))
            for x in s.split()[1:]:
                p=x.split(':')
                if len(p)!=4 or not re.fullmatch(r'[\d.]+',p[0]) or not re.fullmatch(r'[\d.]+',p[1]): out.append((i,'N token odd %s in %s'%(x,cur['name'])))
                elif float(p[0])>=bar+1: out.append((i,'N beyond bar %s in %s'%(x,cur['name'])))
            cur['bars']=max(cur['bars'],1)
        elif t=='SWELL' and re.match(r'SWELL (\S+) .* (\d+)$',s) and re.match(r'[\d.]+$',s.split()[1]):
            cur.setdefault('ops',[]).append(t);cur.setdefault('sw',[]).append((i,cur['bars'] if not cur['rows'] else 0,float(s.split()[1])+float(s.split()[-1]),cur['barnos'][-1] if cur['barnos'] else 1))
        elif t in('SWELL','CLEAR','BEND','DROP','SOUND','LAYER','KEY','TEMPO','SWING','SET'): cur.setdefault('ops',[]).append(t)
        else: out.append((i,'odd line: '+s[:70]))
    for p in pats.values():
        if not p['rows'] and not p['base'] and not p.get('ops'): out.append((p['line'],'empty pattern %s'%p['name']))
        for (i,_,e,bn) in p.get('sw',[]):
            eb=(bn-1)+e/bar
            if eb>p['bars']+0.15: out.append((i,'SWELL reaches %.2f bars, pattern %s has %d'%(eb,p['name'],p['bars'])))
        lb=set(p.get('lb',{}).values())
        if len(lb)>1: out.append((p['line'],'rows of unequal length in %s %s'%(p['name'],p['lb'])))
        if p['name'] not in used and not any(q['base']==p['name'] for q in pats.values()): out.append((p['line'],'defined, never used: %s'%p['name']))
    for u,v in used.items():
        if u not in pats and u in INS: continue
        if u not in pats: out.append((v[0][0],'USED, NOT DEFINED: %s'%u));continue
        pb=pats[u]['bars']
        for (i,a,b,sn) in v:
            if pb and (b-a+1)%pb and (b-a+1)>pb: out.append((i,'span %d-%d of %s = %d bars, pattern has %d'%(a,b,u,b-a+1,pb)))
    dbl=[k for k,v in Counter(x['name'] for x in secs).items() if v>1]
    if dbl: out.append((0,'SECTION name twice %s'%dbl))
    for x in secs:
        if x['bars']:
            cov=set()
            for a,b,_,_ in x['pl']: cov|=set(range(a,b+1))
            if len(cov)<x['bars']: out.append((x['line'],'section %s bars=%s only covered %s'%(x['name'],x['bars'],sorted(cov))))
    head=Counter(l.split()[0] for l in L if re.match(r'(SONG|TEMPO|METRE|SWING|KEY|END)\b',l))
    out.append((0,'heads %s; sections %s = %d bars'%(dict(head),[(x['name'],x['bars']) for x in secs],sum(x['bars'] or 0 for x in secs))))
    # adjacent equal lines
    for i in range(1,len(L)):
        if L[i].strip() and L[i]==L[i-1] and not L[i].startswith('M '): out.append((i+1,'same line twice in a row'))
    return sorted(out),pats,secs,used
