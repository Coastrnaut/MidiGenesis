# Quickstart: validate RP-039 (C01-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C01.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C01-R2'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[c['work_key'] for c in r['contrary']])"`
   → expect `3 1` and `doi:10.52202/079017-0774` among the contrary keys (or a screening row explaining its drop).
2. The merged item has `revision` 3, `merged_from` `scout-contra`; its `cache_sha256` equals the recomputed hash of
   `../../pdf/arxiv-2405.21047.pdf`.
3. The note has <= 4 sentences, names only C01-R2 links/contrary items, and any statement about MidiGenesis is
   labelled as a design property.
4. `grep -c 2405.21047 lit/screening-C01.csv lit/search-log-C01.jsonl` → at least 1 each.
5. `git status --short` shows changes only in the three lit files (plus spec directories).
6. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
