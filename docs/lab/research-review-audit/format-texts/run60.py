import subprocess,re,os,time
B="C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin/midigenesis.exe"
def midi(p):
    """{track: (notes [(start,dur,pitch,vel)], bends [(tick,semitones)], cc11 [(tick,value)])}; ticks per sixteenth = division/4"""
    d=open(p,"rb").read(); div=int.from_bytes(d[12:14],"big"); i=14; out={}
    while i<len(d):
        L=int.from_bytes(d[i+4:i+8],"big"); j=i+8; end=j+L; t=run=0; on={}; N=[]; W=[]; C=[]; name=""
        def var(j):
            v=0
            while True:
                c=d[j]; j+=1; v=v*128+(c&127)
                if c<128: return v,j
        while j<end:
            x,j=var(j); t+=x; s=d[j]
            if s&128: j+=1; run=s if s<0xF0 else run
            else: s=run
            if s>=0xF0:
                k=d[j] if s==0xFF else -1; j+=s==0xFF; l,j=var(j)
                if k==3: name=d[j:j+l].decode("latin1")
                j+=l; continue
            k=s>>4; a=d[j]; b=d[j+1] if k not in(12,13) else 0; j+=1 if k in(12,13) else 2
            if k==9 and b: on.setdefault(a,[]).append((t,b))
            elif k in(8,9) and on.get(a): q,v=on[a].pop(0); N.append((q,t-q,a,v))
            elif k==14: W.append((t,round(((a|b<<7)-8192)/4096,2)))
            elif k==11: C.append((t,a,b))
        if N or W or C: out[name]=(sorted(N),W,C)
        i=end
    return div//4,out
def go(n,body,dia="industrial",head='CHART 3\nSONG "T"\nTEMPO 100\nMETRE 4/4\nKEY C D Eb F G Ab Bb\n'):
    f=re.sub(r"\W+","_",n)[:40]; open(f+".mgchart","w",newline="\n").write(head+body+"END OF SONG\n"); o=f"{f}-{time.time_ns()}.mid"
    r=subprocess.run([B,"midi-export",f+".mgchart","--dialect",dia,"--out",o],capture_output=True,text=True,timeout=60); print("##",n,"rc",r.returncode,(r.stdout+r.stderr).strip().replace("\n"," / ")[:330])
    return midi(o) if r.returncode==0 else (120,{})
def show(r,what="nbc"):
    s,o=r
    for k,(N,W,C) in o.items():
        if "n" in what: print("   ",k,"notes",[(round(a/s+1,2),round(d/s,2),p,v) for a,d,p,v in N][:14],len(N))
        if "b" in what and W: print("   ",k,"bends",len(W),[(round(a/s+1,2),b) for a,b in W][:3],"..",[(round(a/s+1,2),b) for a,b in W][-1])
        if "c" in what and C: print("   ",k,"cc",len(C),[(round(a/s+1,2),x,v) for a,x,v in C][:6])
S='SECTION "A" bars=%d\n'
if __name__=="__main__":
    show(go("D1 chug with dashes",'PAT g GTL\nG X--- x--- O--- .... : C2 C2 C2\n'+S%1+'1 g\n'),"n")
    show(go("D3 over leaves bend",'PAT a BASS\nBEND 1 0 > -2 4\nM C2 16\nPAT b BASS\nM G2 16\n'+S%1+'1 a\n1 b over\n'),"nb")
    show(go("D4 derived lane has no bend",'PAT a BASS\nBEND 1 0 > -2 4\nM C2 16\n'+S%1+'1 a\n1 SEQ from BASS up=12\n'),"nb")
    show(go("D6 swing moves note not bend",'PAT a BASS\nBEND 2 0 > -1 2\nM r 1 C2 15\n'+S%1+'1 a\n',head='CHART 3\nSONG "T"\nTEMPO 100\nMETRE 4/4\nSWING 66\nKEY C D Eb F G Ab Bb\n'),"nb")
    show(go("D7 loop ignores from",'PAT a BASS\nM C2 16\nM D2 16\n'+S%2+'1-2 a loop from=2\n'),"n"); show(go("D7 control: from without loop",'PAT a BASS\nM C2 16\nM D2 16\n'+S%2+'1-2 a from=2\n'),"n")
    show(go("D10 steps select notes only",'PAT a BASS\nBEND 1 0 > -2 4\nM C2 4 D2 4 Eb2 4 F2 4\n'+S%1+'1:13-16 a\n'),"nb")
    show(go("D11 pump in 6/8",'PAT a BASS\nPUMP 50\nM C2 12\n'+S%1+'1 a\n',head='CHART 3\nSONG "T"\nTEMPO 100\nMETRE 6/8\nKEY C D Eb F G Ab Bb\n'),"c")
    show(go("D12 mark after a bracket",'PAT a STRINGS\nM [E3 G3] 8! E3 8!\n'+S%1+'1 a\n'),"n")
    show(go("D16 len on guitar",'PAT a GTL len=0.3\nG O--- x... .... .... : C2 C2\n'+S%1+'1 a\n'),"n"); show(go("D16 control: len on bass",'PAT a BASS len=0.3\nG O... x... .... .... : C2 C2\n'+S%1+'1 a\n'),"n")
    show(go("D17 whole chord dropped",'PAT a STRINGS\nM [C4 C8] 16\n'+S%2+'1 a\n2 a up=24\n'),"n")
    show(go("D20 repeat in M",'PAT a BASS\nM C2*4 4 D2 12\n'+S%1+'1 a\n'),"n")
