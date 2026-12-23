import struct,sys
def tracks(f):
    d=open(f,'rb').read();n,div=struct.unpack('>HH',d[10:14]);p=14;out=[]
    for _ in range(n):
        ln=struct.unpack('>I',d[p+4:p+8])[0];q=p+8;end=q+ln;t=0;st=0;on={};notes=[];name=''
        def v(q):
            x=0
            while True:
                b=d[q];q+=1;x=x<<7|b&127
                if b<128: return x,q
        while q<end:
            dt,q=v(q);t+=dt
            if d[q]&128: st=d[q];q+=1
            if st==0xff:
                ty=d[q];l,q=v(q+1)
                if ty==3: name=d[q:q+l].decode('utf8','replace')
                q+=l
            elif st in(0xf0,0xf7): l,q=v(q);q+=l
            elif st>>4 in(12,13): q+=1
            else:
                a,b=d[q],d[q+1];q+=2
                if st>>4==9 and b: notes.append([t,a,b,None]);on[a]=notes[-1]
                elif st>>4 in(8,9) and a in on: on.pop(a)[3]=t
        out.append((name,notes));p=end
    return div,out
if __name__=='__main__':
    f,tr,step0,steps=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
    div,T=tracks(f)
    print(f[-22:],div,[x[0] for x in T][:20])
    for nm,ns in T:
        if tr.lower() in nm.lower():
            print(nm,[(round(a/div*4+1-step0,2),p,v,round((e-a)/div*4,2)) for a,p,v,e in ns if step0<=a/div*4+0.3<step0+steps])
