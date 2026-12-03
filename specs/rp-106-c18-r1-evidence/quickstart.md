# Quickstart: validate RP-106 (C18-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C18.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C18-R1'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[l['work_key'] for l in r['links'] if l.get('merged_from')])"`
   → `5 3 ['doi:10.5281/zenodo.849592']` if merged (or `4 2 []` with a screening row explaining the drop).
2. Every item with `merged_from` has `revision` 3 and `music_domain`; recompute its PDF hash in `../../pdf/` and compare
   with `cache_sha256`.
3. No `work_key` appears in both lists of C18-R1.
4. Count the note's sentences (<= 4); it mentions production (Kim et al.) and names only C18-R1 items.
5. `grep -c "C18-R1" lit/screening-C18.csv` rises by 1 and `grep -c "RP-106" lit/search-log-C18.jsonl` >= 1.
6. `git status --short` shows changes only in `lit/C18.json`, `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`
   and this spec directory.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes (no product change).
