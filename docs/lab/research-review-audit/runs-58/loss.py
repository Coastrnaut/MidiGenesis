import csv,collections
B='C:/GIT/MidiGenesis-tmp/'
rd=lambda p:list(csv.DictReader(open(B+p,encoding='utf-8-sig'),delimiter='\t'))
P=rd('research-r/r5codex/a-per-chart.tsv'); print(P[0].keys(),len(P)); print(P[0])
C=rd('f1-corpus/check-400.tsv'); print(C[0].keys()); print(C[0])
acc=collections.Counter((r.get('profile') or r.get('dialect') or r['id'][:3],r['raw_accepted'],r['source_accepted']) for r in C); print(acc)
