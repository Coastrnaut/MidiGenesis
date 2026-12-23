import re,os
from lib import *
P='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/paper/'; R='C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/paper-exp/run1/'
T=Table(); A=T.add; tr=open(P+'technical-report.md',encoding='utf-8').read().split('\n'); d=jload(P+'exp/x8-results.json')
K={'Claude direct':'claude-direct-mgl','Claude tools':'claude-tools','Qwen direct':'local-llm','Qwen tools':'local-llm-tools','P-text':'P-text','P-hint':'P-hint'}
for i,l in enumerate(tr,1):
    m=re.match(r'\| (Claude direct|Claude tools|Qwen direct|Qwen tools|P-text|P-hint), (2026|7) \| (.*) \|$',l)
    if m:
        c=[x.strip() for x in m[3].split('|')]; q=d['m5_adherence']['per_arm'][f'{K[m[1]]}, seed {m[2]}']; w=f'T:{i}'
        A(w,'T7 cells',c[0],q['cells'],'x8-results'); A(w,'T7 realised',c[1],q['realised'],'x8-results')
        for j,a in enumerate(('tempo','key','metre')):
            z=q[a]; it,pp=c[2+2*j].split('/'),c[3+2*j].split('/')
            for x,y,n in ((it[0],z['itt_satisfied'],'ITT met'),(it[1],z['stated'],'ITT n'),(pp[0],z['pp_satisfied'],'PP met'),(pp[1],z['pp_n'],'PP n')): A(w,f'T7 {m[1]} {m[2]} {a} {n}',x,y,'x8-results')
    m=re.match(r'\| (2026|7) \| (Claude direct|Claude tools|Qwen direct|Qwen tools) \| (.*) \|$',l)
    if m:
        c=[[int(y) for y in x.split(',')] for x in m[3].split('|')]
        for j,(a,px,st_) in enumerate((('key','P-text','ITT'),('key','P-text','PP'),('tempo','P-hint','ITT'),('tempo','P-hint','PP'))):
            z=[p for p in d['m5_adherence']['pairs'] if (p['attribute'],p['proxy'],p['set'],p['seed'],p['llm_arm'])==(a,px,st_,int(m[1]),K[m[2]])]
            assert len(z)==1
            for x,y in zip(c[j],(z[0]['n'],z[0]['llm_only_b'],z[0]['proxy_only_c'])): A(f'T:{i}',f'T8 {m[2]} {m[1]} {a} {st_}',x,y,'x8-results')
    m=re.match(r'\| ([^|]+) \| (\d+)/54 \| (\d+)/55 \| (\d+)/46 \| (\d+)/28 \|$',l)
    if m:
        nm={'More than one TEMPO':'tempo_change (>1 TEMPO)','Metre other than 4/4':'metre_not_4/4','More than one METER':'multiple_METER','ENERGY ramp (TO)':'ENERGY_ramp (TO)','More than one HARMONY':'multiple_HARMONY','THEME (= MOTIF = RHYTHM)':'THEME','THEME ... FROM (= TRANSFORM)':'THEME_FROM (derived)','Per-section IN override':'IN_section_override'}.get(m[1],m[1])
        for a,x in zip(('claude-direct-mgl','claude-tools','local-llm','local-llm-tools'),m.groups()[1:]): A(f'T:{i}','T9 '+m[1],x,d['m6_constructs']['constructs'][nm][a]['plans_using'],'x8-results')
# earlier metric study: exact p from its own counts
A('T:2809','MG-287 phrase development p, 25 of 25 lower','6.0e-8',2/2**25,'counts'); A('T:1357','MG-287 phrase development %',69,100*25/36,'counts'); A('T:1357','MG-287 gap fill %',33,100*12/36,'counts'); A('T:1358','MG-287 leap recovery %',19,100*7/36,'counts')
V=jload(P+'../engineering/metrics-studies/validity-study.json'); q='validity-study.json (today)'
rs={r['outcome']:r['bootstrap_agreement'] for r in V['rank_stability']}
for o,x in (('O1','0.55'),('O2','1.00'),('O3','0.51'),('O4','0.81'),('O5','0.49')): A('T:2817','MG-287 rank stability '+o,x,rs[o],q)
kg={r['metric']:r for r in V['known_groups']}; gm={r['metric']:r for r in V['gaming']}
for a,k,f,x in (('gap fill mean','interval.gap_fill','mean_change','0.262'),('gap fill r','interval.gap_fill','rank_biserial','0.67'),('gap fill p','interval.gap_fill','p','2.5e-4'),('leap recovery r','melody.leap_recovery','rank_biserial','0.29'),('leap recovery p','melody.leap_recovery','p','0.15'),('chord-tone mean','harmony.chord_tone_ratio','mean_change','-0.456')): A('T:2806-2811','MG-287 '+a,x,kg[k][f],q)
A('T:2806-2811','MG-287 gap fill r interval',('0.37','0.88'),kg['interval.gap_fill']['ci95'],q); A('T:2806-2811','MG-287 leap recovery r interval',('-0.11','0.68'),kg['melody.leap_recovery']['ci95'],q)
for a,k,x,y in (('leap recovery','melody.leap_recovery','0.232','-0.029'),('accent alignment','rhythm.accent_alignment','0.159','-0.038'),('phrase development','melody.phrase_development','0.222',None),('gap fill','interval.gap_fill','0.150',None)):
    A('T:2813','MG-287 gaming '+a,x,gm[k]['mean_target_gain'],q)
    if y: A('T:2813','MG-287 gaming others '+a,y,gm[k]['mean_other_change'],q)
b=jload(P+'../engineering/benchmarks/round2-comparative-tuning.json'); o={(x['arm'],x['prompt'],x['seed']):x['outcomes'].get('O3') for x in b['cells'] if x['status']=='ok'}
z=[o[k]-o[('A0',)+k[1:]] for k in o if k[0]=='A1' and o[k] is not None and o.get(('A0',)+k[1:]) is not None]; w=signed_rank(z)
A('M:961 T:1352 T:2815','MG-286 O3 mean difference','-0.152',st.fmean(z),'round2-comparative-tuning.json (today)'); A('M:961 T:1352 T:2815','MG-286 O3 r','-0.920',2*w[3]/(w[4]*(w[4]+1)/2)-1,'round2-comparative-tuning.json (today)')
T.save('more.tsv')
z=jload(R+'x3_results.json')['rows']; print('energy rho',sorted((round(r['rho_notes_per_bar'],3),r['strategy']) for r in z if r['param']=='energy'))
B=[b['brief_id'] for b in jload(P+'exp/briefs.json')['briefs']]; v={b:jload(R+f'gen/{b}_prose_s1.mgproj.analyze.json')['metrics']['rhythm.accent_alignment'] for b in B}; ch=jload('x17.json')['vel']
print(v['B01']); big=0
for b in B: 
    g=v[b]['value']; big+=ch[b]>.05
    print(b,round(g,4),'change',round(ch[b],4),'0.18*value',round(.18*g,4),end=' ; ')
print('\nabove .05:',big)
p3=jload(R+'posthoc/posthoc_x3_levels.json'); print(str(p3)[:900])
