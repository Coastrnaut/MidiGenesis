import subprocess,json,re,sys
B="C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin/midigenesis.exe"
sys.path.insert(0,".")
def notes(p):
    """Note-ons, bend extremes per track from the MIDI bytes."""
    d=open(p,"rb").read(); i=14; n=0; bends=[]
    while i<len(d):
        L=int.from_bytes(d[i+4:i+8],"big"); j=i+8; end=j+L; run=0
        while j<end:
            while d[j]&128: j+=1
            j+=1; s=d[j]
            if s&128: j+=1; run=s if s<0xF0 else 0
            else: s=run
            if s==0xFF: t=d[j]; j+=1; l=0
            if s in(0xFF,0xF0,0xF7):
                l=0
                while True:
                    c=d[j]; j+=1; l=l*128+(c&127)
                    if c<128: break
                j+=l; continue
            k=s>>4; a=d[j]; b=d[j+1] if k not in(12,13) else 0; j+=1 if k in(12,13) else 2
            if k==9 and b: n+=1
            if k==14: bends.append((a|b<<7)-8192)
        i=end
    return n,(min(bends)/4096,max(bends)/4096) if bends else None
H='CHART 2\nSONG "Planted"\nTEMPO 100\nMETRE 4/4\nKEY C D E F G A B\n'
def song(head="",tpt="M C4 4 E4 4 G4 4 C5 4\n",extra="",use="1-2 t\n",after=""): return H+head+f"PAT t TPT\n{tpt}{extra}SECTION \"A\" bars=2\n{use}END OF SONG\n{after}"
S="PAT s SAX\nM C4 4 r 12\n"
C={"0 clean":song(),
"1a up=60 inside range":song(use="1 t\n2 t up=12\n"),"1b up=60 out of range":song(use="1 t\n2 t up=60\n"),
"1c layer up=60 out of range":song(head="LAYER SAX from TPT up=60 in \"A\"\n"),
"2a bend 2":song(tpt="BEND 1 0 > -2 2\nM C4 4 E4 4 G4 4 C5 4\n"),"2b bend 3":song(tpt="BEND 1 0 > -3 2\nM C4 4 E4 4 G4 4 C5 4\n"),
"3a layer plays":song(head="LAYER SAX from TPT up=-12 in \"A\"\n"),"3b layer skipped":song(head="LAYER SAX from TPT up=-12 in \"A\"\n",extra=S,use="1-2 t\n1 s\n"),
"4a control played":song(extra="PAT u SAX\nM C4 4 r 12\nBEND 1 0 > -1 2\nM E4 4 r 12\n",use="1-2 t\n1-2 u\n"),
"4b control in a bar never played":song(extra="PAT u SAX\nM C4 4 r 12\nBEND 1 0 > -1 2\nM E4 4 r 12\n",use="1-2 t\n1 u\n"),
"5 lines after the end":song(after="PAT v SAX\nM C4 4 r 12\nSECTION \"B\" bars=1\n1 v\nEND OF SONG\n")}
import os,time
for k,t in C.items():
    f="planted/"+re.sub(r"\W+","_",k); open(f+".mgchart","w",encoding="utf-8",newline="\n").write(t); o=f"out/{os.path.basename(f)}-{int(time.time())}.mid"
    r=subprocess.run([B,"midi-export",f+".mgchart","--dialect","funk","--out",o],capture_output=True,text=True,timeout=60)
    print("##",k,"rc",r.returncode,notes(o) if os.path.exists(o) else "no MIDI"); print("   ",(r.stdout+r.stderr).strip().replace("\n","\n    ")[:700])
