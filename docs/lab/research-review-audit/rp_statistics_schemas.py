"""Planted fixtures for the evidence schemas (RP-696; results in rp-statistics-wrap.md).

git show origin/main:tools/evidence/record-schemas.json > schemas.json
python -I docs/lab/research-review-audit/rp_statistics_schemas.py schemas.json
A small validator for the keywords those schemas use; it stops on a keyword it does not know. No product code runs.
"""
import json,sys,re,copy
D=json.load(open(sys.argv[1],encoding='utf8'))
T={'object':dict,'array':list,'string':str,'null':type(None)}
KNOWN={'$schema','$id','title','description','$defs','type','required','additionalProperties','properties','items','const','enum','pattern','minimum','oneOf','$ref','if','then','else','not'}
def isT(v,t):
    if t=='integer': return isinstance(v,int) and not isinstance(v,bool)
    if t=='number': return isinstance(v,(int,float)) and not isinstance(v,bool)
    if t=='boolean': return isinstance(v,bool)
    return isinstance(v,T[t])
def chk(v,s,root,p='$'):
    assert set(s)<=KNOWN,set(s)-KNOWN
    e=[]
    if '$ref' in s: e+=chk(v,root['$defs'][s['$ref'].split('/')[-1]],root,p)
    if 'type' in s:
        t=s['type'];t=t if isinstance(t,list) else [t]
        if not any(isT(v,x) for x in t): return e+[f'{p}: type']
    if 'const' in s and v!=s['const']: e.append(f'{p}: const')
    if 'enum' in s and v not in s['enum']: e.append(f'{p}: enum')
    if 'pattern' in s and isinstance(v,str) and not re.search(s['pattern'],v): e.append(f'{p}: pattern')
    if 'minimum' in s and isinstance(v,(int,float)) and v<s['minimum']: e.append(f'{p}: minimum')
    if isinstance(v,dict):
        pr=s.get('properties',{})
        e+=[f'{p}: missing {k}' for k in s.get('required',[]) if k not in v]
        for k,x in v.items():
            if k in pr: e+=chk(x,pr[k],root,p+'.'+k)
            elif s.get('additionalProperties') is False: e.append(f'{p}: extra {k}')
            elif isinstance(s.get('additionalProperties'),dict): e+=chk(x,s['additionalProperties'],root,p+'.'+k)
    if isinstance(v,list) and 'items' in s:
        for i,x in enumerate(v): e+=chk(x,s['items'],root,f'{p}[{i}]')
    if 'oneOf' in s:
        n=sum(not chk(v,x,root,p) for x in s['oneOf'])
        if n!=1: e.append(f'{p}: oneOf {n}')
    if 'not' in s and not chk(v,s['not'],root,p): e.append(f'{p}: not')
    if 'if' in s:
        b=s.get('then') if not chk(v,s['if'],root,p) else s.get('else')
        if b: e+=chk(v,b,root,p)
    return e
H='a'*64;C='b'*40;cn=dict(failing=0,redundant=0,undetermined=0,untested=0)
def run(name,short,doc):
    s=D[f'evidence-{short}.schema.json'];e=chk(doc,s,s);print(f"{'accepted' if not e else 'REFUSED '} | {short} | {name} | {e[:2]}")
def pair(short,ctrl,name,**ch):
    run('control',short,ctrl);d=copy.deepcopy(ctrl)
    for k,v in ch.items():
        if v is DEL: d.pop(k,None)
        else: d[k]=v
    run(name,short,d)
DEL=object()
v='mg.r6.validity/1'
pair('cards',dict(schema=v,outcome='ok',broken=[],stale=[],counts=cn),'outcome ok beside 5 untested',counts=dict(cn,untested=5))
pair('cards',dict(schema=v,outcome='stale',broken=[],stale=['x differs'],counts=cn),'outcome ok beside a stale page',outcome='ok')
side=dict(bundle='a',content_root=H)
cr=dict(schema='midigenesis.r6.cleanroom_report.v1',mode='compare',commit=None,steps=[],failed_step=None,reference=side,candidate=side,content_differences=[],environment_differences=[],invalid=[],worktree=None,worktree_removed=None,main_checkout=None,outcome='identical')
pair('cleanroom',cr,'timestamp-only difference listed as content, no offset',content_differences=[dict(path='s.json',kind='bytes')],outcome='content_differs')
pair('cleanroom',cr,'outcome identical beside a content difference',content_differences=[dict(path='s.mid',kind='bytes')])
dv=dict(schema='midigenesis.r6.deviations.v1',entry='E01',entry_sha256=H,outcome='checked',findings=[],counts=dict(major=0,minor=0),not_declared=[],not_checked=[],registry='r')
pair('deviations',dv,'no findings, 3 conditions not checked',not_checked=['a','b','c'])
pair('deviations',dv,'not_checked left out',not_checked=DEL)
pair('deviations',dv,'empty findings beside counts major 2',counts=dict(major=2,minor=0))
pair('deviation-summary',dict(text='# Deviations\n1 run'),'empty text',text='')
ec=dict(schema='mg.evidence.equiv.compare/1',**{'class':'I'},folders=dict(old='a',new='b'),verdict='identical',counts=dict(identical=1,within_tolerance=0,different=0,not_reproduced=0),files=[dict(path='m.json',verdict='identical',fields_compared=3,first_difference=None)],first_difference=None,excluded=[],tolerances=dict(ratio=1e-9,log_exp=1e-7,statistic_factor=10))
pair('equiv-compare',ec,'metric within tolerance called identical at the top',counts=dict(identical=0,within_tolerance=1,different=0,not_reproduced=0),files=[dict(path='m.json',verdict='within_tolerance',fields_compared=3,first_difference=None)])
pair('equiv-compare',ec,'verdict identical with no file compared',files=[],counts=dict(identical=0,within_tolerance=0,different=0,not_reproduced=0))
pair('equiv-compare',ec,'extra field: synth build name',synth_build='FluidSynth 2.x')
sd=dict(argv=['x'],exit=0,run='r')
er=dict(schema='mg.evidence.equiv.run/1',entry='E01',old_rev=C,new_commit=C,**{'class':'S'},inputs=[],seeds=[1,2],sides=dict(old=sd,new=sd),excluded=[],comparison={},environment=dict(python='3',dirty_tree=False,seed_list_source='manifest'))
pair('equiv-run',er,'class S, seeds null, source missing, both exit 0',seeds=None,environment=dict(python='3',dirty_tree=False,seed_list_source='missing'))
pair('equiv-run',er,'seeds left out',seeds=DEL)
ex=dict(schema='mg.evidence.export/1',rev=C,paths=['scripts/experiments'],files=[dict(path='scripts/experiments/a.py',size=3,sha256=H)])
pair('export',ex,'same name, changed bytes and hash',files=[dict(path='scripts/experiments/a.py',size=3,sha256='c'*64)])
pair('export',ex,'hash left out',files=[dict(path='scripts/experiments/a.py',size=3)])
fr=dict(schema='mg.evidence.freeze/1',action='check',outcome='ok',problems=[])
pair('freeze',fr,'refused check with a problem',outcome='refused',problems=['p'])
pair('freeze',fr,'outcome ok beside a problem',problems=['p'])
pair('freeze',fr,'outcome left out',outcome=DEL)
key=dict(seeds=[1],fixture_set_sha256=H)
pair('registry',dict(entries=[dict(id='E01',key=key,why='',reusable=True,detail={})]),'changed fixture named in detail, still reusable',entries=[dict(id='E01',key=key,why='',reusable=True,detail=dict(field='fixture_set_sha256',reason='changed'))])
cl=dict(timing_keys=[],timing_stages='',timing_entries=[],volatile_keys=[],volatile_strings='',exact='')
rp=dict(schema='midigenesis.r6.reproduce.v1',build_check=dict(ok=True,reason=''),classes=cl,outcome='reproduced',first_difference=None,compared=dict(entries=40,files=100,values=5000))
pair('reproduce',rp,'reproduced with 0 values compared',compared=dict(entries=0,files=0,values=0))
pair('reproduce',rp,'reproduced, compared left out',compared=DEL)
c0={'reproduced':1,'reproduced within tolerance':0,'failed':0,'not reproduced':0}
lg=dict(schema='mg.reproduce_leg/1',leg_id='B',origin_label='same-host',outcome_label='exact',source_sha=C,manifest_sha256=H,os='windows',toolchain='m',patch_status='none',input_set='d',input_manifest_sha256=H,log_path='l',log_sha256=H,entry_verdicts=[dict(entry='E01',verdict='reproduced')],entry_counts=c0,label_conflict='no')
pair('reproduce-leg',lg,'windows leg labelled independent (verified)',origin_label='independent (verified)')
pair('reproduce-leg',lg,'free label "independent"',origin_label='independent')
su=dict(schema='midigenesis.r6.evidence_summary.v1',outcome='complete',counts=dict(ran=2,reused=0),entries=[dict(id='E01',status='ran'),dict(id='E02',status='ran')])
pair('run-all',su,'complete, every entry reused, shown per entry',counts=dict(ran=0,reused=2),entries=[dict(id='E01',status='reused'),dict(id='E02',status='reused')])
pair('run-all',su,'complete, no entries or counts',counts=DEL,entries=DEL)
