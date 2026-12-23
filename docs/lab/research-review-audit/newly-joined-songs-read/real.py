from load import *;import view,sys
S={s['song']:s for s in songs()}
def ab(n):
    s=S[n];P=parts(s['dir']);J=open(s['joined'],encoding='utf8').read()
    cut=len(P[0]) if J.startswith(P[0]+P[1][:5]) else len(P[0])+1
    return J[:cut],J[cut:]
def ctx(n,a,b,clip=300):
    L=''.join(ab(n)).split('\n')
    for i in range(a-1,min(b,len(L))): print(i+1,L[i][:clip])
def g(n,rx,clip=200):
    import re
    for i,s in enumerate(''.join(ab(n)).split('\n')):
        if re.search(rx,s): print(i+1,s[:clip])
if __name__=='__main__':
    for n in sys.argv[1:]: view.show(n,*ab(n))
