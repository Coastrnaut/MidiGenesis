# Quickstart: validate RP-038 (C01-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C01.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C01-R1'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[c['work_key'] for c in r['contrary']])"`
   → expect `3 1` and the contrary list containing `doi:10.24963/ijcai.2025/1134` (or a screening row explaining its drop).
2. Merged item has `revision` 3 and `merged_from` `scout-contra`; recompute
   `python -I -c "import hashlib;print(hashlib.sha256(open('../../pdf/arxiv-2502.18008.pdf','rb').read()).hexdigest())"`
   and compare with its `cache_sha256`.
3. Count the note's sentences (<= 4) and check every work it names is a C01-R1 link or contrary item.
4. `grep -c 2502.18008 lit/screening-C01.csv lit/search-log-C01.jsonl` → at least 1 each.
5. `git status --short` shows changes only in `lit/C01.json`, `lit/search-log-C01.jsonl`, `lit/screening-C01.csv`
   (and this spec directory).
6. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes (no product change).
