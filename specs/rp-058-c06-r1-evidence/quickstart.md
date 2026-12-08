# Quickstart: validate RP-058 (C06-R1)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. JSON parses and shows the reason:
   `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C06.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C06-R1'][0];print(len(r['links']),len(r['contrary']),'no_direct_search' in r)"`
   Expected: links >= 3 (4 if Saunders merged), contrary >= 4 (if Valmeekam merged), True.
2. Merged items carry `revision` 3, `merged_from`, `review_status` "awaiting re-review".
3. For each merged item, recompute sha256 of its `docs/pdf/` file and compare with `cache_sha256`: equal.
4. Argument note: count sentences (<= 4) and check it names Valmeekam or Stechly.
5. `lit/search-log-C06.jsonl`: >= 6 lines tagged `RP-058 no-direct` across >= 2 sources.
6. `lit/screening-C06.csv`: one row per candidate decision with `claim_reason` C06-R1.
7. `git status --short` shows changes only in the three C06 lit files and `specs/rp-058-*`.
