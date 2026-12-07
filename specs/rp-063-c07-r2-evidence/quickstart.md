# Quickstart: validate C07-R2

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C07.json',encoding='utf-8'))['reasons'][1];print(r['id'],len(r['links']),'no_direct_search' in r)"`
   → `C07-R2 5 True` (or more links and False if a direct crash study was added).
2. `grep -c '"C07-R2' docs/lab/paper/evidence/literature/search-log-C07.jsonl` >= 6, with at least 2 distinct `source` values.
3. Count sentences of `argument_note` (<= 4); confirm it states the in-memory limit and does not cite IteraSong as
   evidence.
4. Confirm the reason's `note` mentions C09.
