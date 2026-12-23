"""The 206 recorded moves behind E64's 39 metrics, read from the run folder (group R98).
python -I recorded.py ROWS_JSON (written; the other scripts read it)"""
import json,collections,sys
D='C:/GIT/MidiGenesis-out/rc1/offline/E64-r2/E-64/'
L=lambda f:json.load(open(D+f,encoding='utf8'))
call=lambda n:L('recorded/call-%04d.json'%n)
steps=L('steps.json'); cells={c['song']:c for c in L('cells.json')['cells'] if c['arm']=='null'}
rows=collections.defaultdict(list); texts={}
for s in steps['songs']:
    n=s['song'];c=s['calls'];A={k:call(c['analyze_'+k]) for k in('plan','project','smf1','smf2')}
    M={k:{m['id']:m for m in v['result']['report']['metrics']} for k,v in A.items()}
    cell=cells[n]
    r={k:v['result'].get('realisation',{}) for k,v in A.items()}
    print(n,'crossing',len(cell['moved_crossing']),'project',len(cell['moved_project']),'smf',len(cell['moved_smf']),'loss',len(cell['format_loss']),[(k,x.get('seed'),str(x.get('notes_sha256'))[:8]) for k,x in r.items()])
    for m in cell['moved_crossing']:
        a,b=M['plan'][m],M['smf1'][m]
        rows[m].append((n,None if a['unknown'] else a['value'],None if b['unknown'] else b['value'],a.get('raw'),b.get('raw'),a['explanation'],b['explanation']))
print(len(rows),sum(map(len,rows.values())))
for m in sorted(rows):
    v=rows[m]; d=[(abs(x[1]-x[2]),x) for x in v if x[1] is not None and x[2] is not None]; w=max(d,key=lambda t:t[0]) if d else None
    print(m,'n',len(v),'unk',len(v)-len(d),'max',w and '%.6g'%w[0],w and w[1][0],'| min %.3g'%min(t[0] for t in d) if d else '', '| songs',' '.join(x[0][5:] for x in v))
    if w: print('     ',w[1][1],'->',w[1][2],'|',w[1][5][:110],'=>',w[1][6][:110])
json.dump(rows,open(sys.argv[1],'w'))
