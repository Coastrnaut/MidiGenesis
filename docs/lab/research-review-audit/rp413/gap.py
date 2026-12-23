from lib import *
R='C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/paper-exp/run1/'; P='C:/GIT/MidiGenesis/.claude/worktrees/agent-a9e993195bb6f0444/docs/lab/paper/'
import re
ch=jload('x17.json')['vel']; B=[b['brief_id'] for b in jload(P+'exp/briefs.json')['briefs']]; g={}
for b in B: g[b]=float(re.search(r'([-\d.]+)$',jload(R+f'gen/{b}_prose_s1.mgproj.analyze.json')['metrics']['rhythm.accent_alignment']['explanation'])[1])
print('gap above 17.78:',sum(v>17.78 for v in g.values()),'moved more than 0.05:',sum(ch[b]>.05 for b in B)); print(sorted((round(g[b],2),round(ch[b],4),round(.18*g[b]/64,4)) for b in B))
print('E05 471 texts: p',.95**471,'upper',wilson(0,471)[1])
