# Quickstart: validate RP-107 (C18-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C18.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C18-R2'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[l['work_key'] for l in r['links'] if l.get('merged_from')])"`
   → `5 2 [...]` with both new work keys (or fewer, with screening rows explaining drops).
2. Every item with `merged_from` has `revision` 3 and `music_domain`; recompute its PDF hash in `../../pdf/` and compare.
3. No newly merged `work_key` appears in both lists of C18-R2.
4. The note has <= 4 sentences, names only C18-R2 items, and still concedes confound exploitation and pitch-shift
   failure.
5. `grep -c "C18-R2" lit/screening-C18.csv` rises by 2; `grep -c "RP-107" lit/search-log-C18.jsonl` >= 2.
6. `git status --short` shows changes only in the 3 lit files and this spec directory.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
