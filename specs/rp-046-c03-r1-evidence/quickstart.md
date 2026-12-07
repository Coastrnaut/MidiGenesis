# Quickstart: validate C03-R1

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C03.json',encoding='utf-8'))['reasons'][0];print(r['id'],len([l for l in r['links'] if l['access']=='full_text']),sum(l['directness']=='direct' for l in r['links']))"`
   → `C03-R1 3 1` (or more).
2. Check the merged contrary entry: `revision` 3, `merged_from` "scout-contra"; recompute
   `sha256sum docs/pdf/ax-2001.02360.pdf` and compare with `cache_sha256`.
3. Count sentences of `argument_note` (<= 4) and confirm it names Yeh et al.
4. `grep -c 2001.02360 docs/lab/paper/evidence/literature/screening-C03.csv` >= 1; the search log has the identity queries.
