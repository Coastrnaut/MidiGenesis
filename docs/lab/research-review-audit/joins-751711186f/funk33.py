# MG-4253 by hand: rows of 36 and 33 steps in 4/4 (funk and industrial), 46 in 7/8, a row shorter than a bar, a complete row.
import subprocess,os,re
N='C:/GIT/MidiGenesis-tmp/check-751711186f/bin/midigenesis.exe'; W='C:/GIT/MidiGenesis-tmp/research-r/u751/f33/'; os.makedirs(W,exist_ok=True)
def ex(text,name,d,*a):
    f=W+name; open(f+'.mgchart','w',encoding='utf-8',newline='\n').write(text)
    if os.path.exists(f+'.mid'): os.remove(f+'.mid')
    r=subprocess.run([N,'midi-export',f+'.mgchart','--dialect',d,'--out',f+'.mid',*a],capture_output=True,text=True,encoding='utf-8',errors='replace'); return r.returncode,(open(f+'.mid','rb').read() if os.path.exists(f+'.mid') else None),' '.join((r.stdout+r.stderr).split())
def chart(row,m,d): return f'CHART 3\nSONG "T"\nTEMPO 100\nMETRE {m}\nKEY C D E F G A B\nSEED 1\nPAT a {'KIT' if d=='funk' else 'MACH'}\nsnare {row}\nSECTION "A" bars={max(1,-(-len(row)//(16 if m=="4/4" else 14)))}\n{"1-"+str(max(1,-(-len(row)//(16 if m=="4/4" else 14)))) if len(row)>16 else "1"} a\nEND OF SONG\n'
for d in('funk','industrial'):
    for n,m in((36,'4/4'),(33,'4/4'),(46,'7/8'),(12,'4/4'),(32,'4/4')):
        b=16 if m=='4/4' else 14; row=('x...'*20)[:n]; full=row+'.'*(-n%b); a=ex(chart(row,m,d),f'{d}{n}a',d); c=ex(chart(full,m,d),f'{d}{n}b',d); s=ex(chart(row,m,d),f'{d}{n}s',d,'--strict-warnings')
        print(d,n,m,'exit',a[0],'same MIDI as filled by hand:',a[1] is not None and a[1]==c[1],'| strict exit',s[0],'|',re.sub(r'.*?((?:warning|error)[^|]*?bar_steps.*|error.*)',r'\1',a[2])[:230])
