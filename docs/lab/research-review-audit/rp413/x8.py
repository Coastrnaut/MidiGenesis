import re
from lib import *
P='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/paper/'
d=jload(P+'exp/x8-results.json'); T=Table(); A=T.add
tr=open(P+'technical-report.md',encoding='utf-8').read().split('\n')
arms=['claude-direct-mgl','claude-tools','local-llm','local-llm-tools']
c=d['inputs_coverage']; S=lambda f:[f(a) for a in arms]
for w,f,p in (('recorded',lambda a:c[a]['recorded_cells'],(56,55,59,59)),('accepted',lambda a:c[a]['recorded_ok'],(54,55,46,28)),('unrealised',lambda a:d['m1_acceptance'][a]['plans_with_unrealized_note'],(38,23,5,13)),
  ('valid',lambda a:d['m1_acceptance'][a]['compile_ok'],(54,55,46,28)),('rerun',lambda a:d['m2_determinism'][a]['identical_bytes'],(54,55,46,28)),('roundtrip',lambda a:d['m3_roundtrip'][a]['identical_events'],(54,55,46,26))):
    for a,q,v in zip(arms,p,S(f)): A('M:818-850',f'X8 {w} {a}',q,v,'x8-results')
    A('M:50 M:818-850',f'X8 {w} all',{'recorded':229,'accepted':183,'unrealised':79,'valid':183,'rerun':183,'roundtrip':181}[w],sum(S(f)),'x8-results')
A('M:865','X8 direct hash',181,d['m4_census']['identical_direct'],'x8-results'); A('M:865','X8 v1 re-encoding',2,d['m4_census']['identical_via_v1_reencoding'],'x8-results')
A('T:1257','min preserved','0.989209',275/278,'counts'); A('T:1257','X8 lost',8,3+5,'counts')
# Table T7 from the pairs list
print(json.dumps(d['m5_adherence']['pairs'][0])); print(json.dumps(d['m5_adherence']['per_arm']['claude-direct-mgl, seed 2026'])[:900]); print(json.dumps(d['m5_adherence']['key_exploratory_p_post_hoc'])[:600]); print(json.dumps(d['m5_adherence']['declared_scale_note_share_post_hoc'])[:1200]); print(json.dumps(d['m6_constructs']['constructs']['PPQ']), list(d['m6_constructs']['constructs']))
for b,p in ((10,'0.00195'),(7,'0.0156'),(4,'0.125')): A('T:1319',f'McNemar {b},0',p,mcnemar(b,0),'counts')
T.save('x8.tsv')
