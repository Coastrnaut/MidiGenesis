from lib import *
d=jload('x17.json'); prof=d['profile']; B=list(prof); G=defaultdict(list)
for b in B: G[prof[b]].append(b)
big=max(G,key=lambda k:len(G[k])); oth=[b for b in B if prof[b]!=big]; print({k:len(v) for k,v in G.items()})
f=lambda t: '['+', '.join(f'{x:.3f}' for x in t)+']'
def rep(nm,v,stat=st.fmean):
    v=dict(zip(B,v)) if isinstance(v,list) else v
    gm=[st.fmean(v[b] for b in g) for g in G.values()]; w=signed_rank(gm)
    cl=boot([[v[b] for b in g] for g in G.values()],lambda q:st.fmean(x for g in q for x in g))
    print(f"{nm}: 24 pieces {st.fmean(v.values()):.3f} {f(boot(list(v.values()),st.fmean))} | the 19 {st.fmean(v[b] for b in G[big]):.3f} {f(boot([v[b] for b in G[big]],st.fmean))} | the 5 {st.fmean(v[b] for b in oth):.3f}, {min(v[b] for b in oth):.3f} to {max(v[b] for b in oth):.3f} | six presets, one value each {st.fmean(gm):.3f} {f((st.fmean(gm)-2.5705818*st.stdev(gm)/6**.5, st.fmean(gm)+2.5705818*st.stdev(gm)/6**.5))} (t) | presets resampled whole {f(cl)}")
    return v,gm,w
for m,v in d['x6'].items():
    v,gm,w=rep('X6 '+m,v)
    n19=[v[b] for b in G[big]]; print('    lower: in the 19',sum(x<0 for x in n19),'in the 5',sum(v[b]<0 for b in oth),'of six presets',sum(x<0 for x in gm),'| two-sided p: 24 pieces %.2g, 19 pieces %.2g, six presets %.3g'%(signed_rank(v.values())[2],signed_rank(n19)[2],w[2]))
rep('X7 fraction',d['x7'])
print('X7 null 0.70 minus 5 others:',{prof[b]:round(d['x7'][b],3) for b in oth})
x5={k[:3] if k[:1]=='B' else k.split('/')[-1][:3]:v for k,v in d['x5'].items()}; rep('X5 share of notes lost',{b:x5[b] for b in B})
v=d['vel']; print('X6 accent alignment within 0.05 under velocity: the 19:',sum(v[b]<=.05 for b in G[big]),'the 5:',sum(v[b]<=.05 for b in oth)); print('values close to 0.05:',sorted(round(x,4) for x in v.values() if abs(x-.05)<.01))
# smallest standardised shift found with power 0.8, one-sided 0.05, exact noncentral t by simulation of the normal formula
def mde(n,a=.05,sides=1):
    # noncentral t power by numerical integration over s
    def crit():
        lo,hi=0,50
        for _ in range(60):
            m=(lo+hi)/2; lo,hi=(m,hi) if t_upper(m,n-1)>a/sides else (lo,m)
        return lo
    c=crit(); k=n-1; N=400; Phi=lambda x:.5*math.erfc(-x/2**.5)
    def power(dl):
        s=0; lo,hi=1e-6,3.
        for i in range(N):
            u=lo+(hi-lo)*(i+.5)/N; pdf=2*k*u*math.exp((k/2-1)*math.log(k*u*u)-k*u*u/2-(k/2)*math.log(2)-math.lgamma(k/2)); s+=pdf*(1-Phi(c*u-dl*n**.5))*(hi-lo)/N
        return s
    lo,hi=0,3.
    for _ in range(40): m=(lo+hi)/2; lo,hi=(m,hi) if power(m)<.8 else (lo,m)
    return lo
for n in (10,14,24,25,30,83): x=mde(n); print('n',n,'t test d',round(x,3),'signed-rank (divide by sqrt(3/pi))',round(x/(3/math.pi)**.5,3))
