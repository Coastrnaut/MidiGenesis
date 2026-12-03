# Quickstart: validate RP-094 (C15-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C15.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C15-R1'][0];print([(l['work_key'],l.get('directness'),l.get('merged_from')) for l in r['links']]);print([c['work_key'] for c in r['contrary']])"`
   → the three counted links unchanged; `doi:10.5334/tismir.357` and `doi:10.2197/ipsjjip.34.998` in links and
   `doi:10.30535/mto.28.2.6` in contrary with `merged_from` `scout-theory` (or screening rows explaining drops).
2. `grep -c "C15,C15-R1" claim-evidence-matrix.csv` → unchanged (merged items are not counted).
3. Recompute each merged item's hash:
   `python -I -c "import hashlib,sys;print(hashlib.sha256(open(sys.argv[1],'rb').read()).hexdigest())" ../../pdf/tismir2026-mpb-corpus.pdf`
   (and the two others) and compare with `cache_sha256`.
4. Count the note's sentences (<= 4); every work it names is a counted C15-R1 link or a merged item marked
   "(pending re-review)".
5. `grep -c "RP-094" lit/search-log-C15.jsonl` >= 3 and `grep -c "C15-R1" lit/screening-C15.csv` grows by 3.
6. `git status --short` shows changes only in `lit/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv`
   (and spec directories).
7. From repo root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes (no product change).
