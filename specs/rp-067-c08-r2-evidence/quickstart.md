# Quickstart: validate C08-R2

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C08.json',encoding='utf-8'))['reasons'][1];print(r['id'],len([l for l in r['links'] if l['access']=='full_text']),sum(l['directness']=='direct' for l in r['links']))"`
   → `C08-R2 4 1` if merged (`3 1` if dropped).
2. Merged link: `revision` 3, `merged_from` "scout-repro"; `sha256sum docs/pdf/repro-mirdata-ismir2019.pdf` equals
   `cache_sha256`.
3. `argument_note` has <= 4 sentences, names the metrical-level counterevidence and calls mirdata an analogy.
4. `grep -c zenodo.3527749 docs/lab/paper/evidence/literature/screening-C08.csv` >= 1; the search log has the identity queries.
