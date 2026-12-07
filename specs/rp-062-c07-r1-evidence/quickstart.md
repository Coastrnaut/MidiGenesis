# Quickstart: validate C07-R1

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C07.json',encoding='utf-8'))['reasons'][0];print(r['id'],len(r['links']),sum(l.get('directness')=='direct' for l in r['links']))"`
   → `C07-R1 5 2` (MOODS is direct but partial; counted direct is 1, see the matrix row for SeraEdit).
2. Check the merged contrary entry: `revision` 3, `merged_from` "scout-contra"; `sha256sum docs/pdf/arxiv-1402.2237.pdf`
   equals its `cache_sha256`.
3. Count sentences of `argument_note` (<= 4) and confirm it names Bailis et al.
4. `grep -c 1402.2237 docs/lab/paper/evidence/literature/screening-C07.csv` >= 1; the search log has the identity queries.
