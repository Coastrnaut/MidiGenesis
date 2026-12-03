# Quickstart: validate RP-089 (C13-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C13.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C13-R4'][0];print([(l['work_key'],l.get('directness'),l.get('music_domain')) for l in r['links']]);print(r.get('missingness_gap'))"`
   → links include `doi:10.1007/s10844-013-0249-4`, `doi:10.1007/s10994-023-06309-w`, `arxiv:2406.10229` (or
   screening rows explain drops); either a verified missingness hit or a one-line `missingness_gap`.
2. Every merged item has `revision` 3, `merged_from`, `music_domain`; recomputed PDF hashes equal `cache_sha256`.
3. `grep -c '"notes": "RP-089 missingness' lit/search-log-C13.jsonl` (or equivalent) is at least 6, over 2 or more
   sources.
4. The note has <= 4 sentences, concedes Urbano 2011's sign stability and states the missingness gap or the new hit.
5. `lit/screening-C13.csv` has new C13-R4 rows for the 3 scout works and any screened hits.
6. `git status --short` shows changes only in the 3 lit files and this spec directory (`docs/pdf/` is gitignored).
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
