# Quickstart: validate RP-108 (C18-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C18.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C18-R3'][0];print(len(r['links']),[l['work_key'] for l in r['links'] if l.get('merged_from')],[c['work_key'] for c in r['contrary'] if c.get('merged_from')])"`
   → `4 ['doi:10.1140/epjds/s13688-025-00531-3'] ['doi:10.1007/s13735-019-00169-8']` (or screening rows for drops).
2. Every item with `merged_from` has `revision` 3 and `music_domain`; Vall et al. has `also_offered_by`; recompute
   PDF hashes in `../../pdf/` and compare.
3. Vall et al. appears exactly once in C18-R3, in `contrary`.
4. The note has <= 4 sentences, names only C18-R3 items, and concedes Vall et al. and the arc disagreement.
5. `grep -c "C18-R3" lit/screening-C18.csv` rises by 2; `grep -c "RP-108" lit/search-log-C18.jsonl` >= 2.
6. `git status --short` shows changes only in the 3 lit files and this spec directory.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
