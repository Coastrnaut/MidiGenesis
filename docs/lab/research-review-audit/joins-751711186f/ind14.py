# MG-4253 on the 14 older industrial songs: original text on the new program against my own filled text (chk-r48/fix).
import json,os,re,subprocess,hashlib
R='C:/GIT/MidiGenesis-tmp/research-r/'; N='C:/GIT/MidiGenesis-tmp/check-751711186f/bin/midigenesis.exe'; O='C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin/midigenesis.exe'; W=R+'u751/ind14/'; os.makedirs(W,exist_ok=True)
def ex(p,f,o,*a):
    r=subprocess.run([p,'midi-export',f,'--dialect','industrial','--out',o,*a],capture_output=True,text=True,encoding='utf-8',errors='replace'); return r.returncode,r.stdout+r.stderr
sha=lambda f:hashlib.sha256(open(f,'rb').read()).hexdigest()[:12] if os.path.exists(f) else None
for k in 'i003 i034 i036 i038 i042 i043 i046 i053 i065 i066 i071 i080 i083 i086'.split():
    f=R+f'runs-48/old/{k}.mgchart'; a,b,c,d=(W+f'{k}-{x}.mid' for x in('new','old','strict','fixnew'))
    for q in(a,b,c,d):
        if os.path.exists(q): os.remove(q)
    rn,tn=ex(N,f,a); ro,_=ex(O,f,b); rs,_=ex(N,f,c,'--strict-warnings'); ex(N,R+f'chk-r48/fix/{k}.mgchart',d)
    w=re.findall(r'.*(?:bar_steps|drum row).*',tn)
    want=[i+1 for i,(x,y) in enumerate(zip(open(f,encoding='utf-8').read().split('\n'),open(R+f'chk-r48/fix/{k}.mgchart',encoding='utf-8').read().split('\n'))) if x.rstrip()!=y.rstrip()]
    got=sorted({int(m) for l in w for m in re.findall(r'line (\d+)',l)})
    print(k,'new',rn,'old',ro,'strict',rs,'| same MIDI as my filled text (old exporter, new exporter):',sha(a)==sha(R+f'chk-r48/fix/{k}.mid')!=None,sha(a)==sha(d),'| lines want',want,'got',got,'' if want==got else 'DIFFERENT',w[0][:200] if k=='i003' and w else '')
