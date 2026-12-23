# New MIDI against the MIDI of the released build for every song that both joined; and the songs that were held then.
import os,hashlib,json,collections
h=lambda f:hashlib.sha256(open(f,'rb').read()).hexdigest() if os.path.exists(f) else None
C=collections.Counter(); D=[]
for o in [o for f in('jx0','jx1','jx7') for o in json.load(open(f+'/out.json'))]:
    k=o['cell'].replace(':','-'); a,b=h(f'cmp/{k}-new.mid'),h(f'cmp-old/{k}-new.mid')
    c='joined, no MIDI' if o['joined'] and not a else 'not joined' if not o['joined'] else 'not joined or not there on the released build' if not b else 'same as released build' if a==b else 'DIFFERENT'
    C[c]+=1
    if c in('DIFFERENT','joined, no MIDI') or c.startswith('not joined or'): r=json.load(open(o['rec'],encoding='utf-8')); D.append((o['cell'],c,o['state'],o['code'],(a or '')[:10],str((r.get('joined') or {}).get('bar_rule_version'))))
print(sum(C.values()),C); print(*D,sep='\n')
