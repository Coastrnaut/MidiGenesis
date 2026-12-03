# Quickstart: validate RP-109 (C18-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C18.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C18-R4'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[l['work_key'] for l in r['links'] if l.get('merged_from')])"`
   → `5 4 ['arxiv:2509.16662', 'doi:10.5920/jcms.950']` (or fewer, with screening rows explaining drops).
2. Every item with `merged_from` has `revision` 3 and `music_domain`; recompute PDF hashes in `../../pdf/` and compare.
3. Choi et al.'s `version` is "preprint" unless a verified published record is attached.
4. The note has <= 4 sentences, names only C18-R4 items, and concedes method dependence and incomplete recall.
5. `grep -c "C18-R4" lit/screening-C18.csv` rises by 2; `grep -c "RP-109" lit/search-log-C18.jsonl` >= 2.
6. `git status --short` shows changes only in the 3 lit files and this spec directory.
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
