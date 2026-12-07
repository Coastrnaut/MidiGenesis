# Quickstart: validate C03-R2

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C03.json',encoding='utf-8'))['reasons'][1];print(r['id'],len(r['links']),sum(l['directness']=='direct' for l in r['links']),len(r.get('no_direct_search',{}).get('queries',[])))"`
   → `C03-R2 >=3 >=1 >=6` (last value may be 0 if a structural-parameter link was added).
2. Each `no_direct_search` query appears in `docs/lab/paper/evidence/literature/search-log-C03.jsonl`.
3. `argument_note` has <= 4 sentences and a concession.
