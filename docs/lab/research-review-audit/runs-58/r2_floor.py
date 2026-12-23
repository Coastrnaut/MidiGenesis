"""R2's adaptive rule with the floor of 120 and of 155: exact error rate, power and average size. Definitions: steer-dialogue/research-r2-power-check.md."""
from math import comb
B=lambda n,p:[comb(n,k)*p**k*(1-p)**(n-k) for k in range(n+1)]
T=[120]*12+[131,142,153,164,175,187,198,209]+[220]*21
def reject(K,a=.025):            # exact two-sided sign test: values of b that reject
    c=[comb(K,i)/2**K for i in range(K+1)]; s=0; m=-1
    while m+1<=K and 2*(s+c[m+1])<=a: m+=1; s+=c[m]
    return m
def run(floor,pd,q):
    d=B(40,pd); tot=size=0
    for D,w in enumerate(d):
        N=max(T[D],floor); size+=w*N
        for j,x in enumerate(B(N-40,pd)):
            K=D+j; m=reject_[K]
            if m>=0 and w*x>1e-14:
                P=bins(K,q); tot+=w*x*(sum(P[:m+1])+sum(P[K-m:]))
    return tot,size
reject_=[reject(K) for K in range(221)]; cache={}
def bins(K,q): return cache.setdefault((K,q),B(K,q))
if __name__=="__main__":
    for f in(120,155):
        for pd in(.2,.3,.4,.5):
            a,n=run(f,pd,.5); p,_=run(f,pd,(pd+.15)/(2*pd)); print(f"floor {f} pd {pd}: type I {a:.4f}  power {p:.4f}  average pairs {n:.1f}  both null, family-wise {1-(1-a)**2:.4f}")
