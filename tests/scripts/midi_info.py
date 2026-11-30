"""Print tempo, time signature, tracks, markers and length of SMF files (test helper for CLI metre checks)."""
import struct,sys,os
def vlq(b,i):
    v=0
    while True:
        c=b[i]; i+=1; v=(v<<7)|(c&0x7f)
        if c<0x80: return v,i
for f in sys.argv[1:]:
    b=open(f,"rb").read(); fmt,ntr,div=struct.unpack(">HHH",b[8:14]); i=14; names=[];tempos=[];ts=[];marks=[];end=0
    for t in range(ntr):
        L=struct.unpack(">I",b[i+4:i+8])[0]; j=i+8; e=j+L; tick=0; rs=None; nm=None; notes=0
        while j<e:
            d,j=vlq(b,j); tick+=d; s=b[j]
            if s==0xFF:
                ty=b[j+1]; ln,k=vlq(b,j+2); data=b[k:k+ln]; j=k+ln
                if ty==3: nm=data.decode("latin1")
                elif ty==0x51: tempos.append(round(60e6/int.from_bytes(data,"big"),2))
                elif ty==0x58: ts.append(f"{data[0]}/{2**data[1]}")
                elif ty==6: marks.append(data.decode("latin1"))
            elif s in (0xF0,0xF7): ln,k=vlq(b,j+1); j=k+ln
            else:
                if s&0x80: rs=s; j+=1
                hi=rs&0xF0; n=1 if hi in (0xC0,0xD0) else 2
                if hi==0x90 and b[j+1]>0: notes+=1
                j+=n
        end=max(end,tick); names.append(f"{nm} ({notes} notes)"); i=e
    print(f"timesig={ts[0] if ts else 'none'}")
    print(os.path.basename(f), f"| tempo {tempos[:2]} | time sig {ts[:2]} | tracks: {', '.join(names[1:])} | markers: {', '.join(marks)} | length {end/div:.0f} beats")
