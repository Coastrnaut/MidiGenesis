# Quickstart: validate RP-070 (C09-R1)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. JSON parses and shows the reason:
   `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C09.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C09-R1'][0];print(len(r['links']),len(r['contrary']),type(r.get('no_direct_search')).__name__)"`
   Expected: links 3 (unchanged), contrary = pre-feature count + number of candidates merged (3 + 2 = 5 when both are
   merged), `str`.
2. Merged contrary items carry `revision` 3, `merged_from`, `bearing`, `review_status` "awaiting re-review".
3. For each merged item, recompute sha256 of its `docs/pdf/` file and compare with `cache_sha256`: equal.
4. Argument note: <= 4 sentences; names Zheng et al.; mentions NTFS and the WAL error without a power fault.
5. `lit/search-log-C09.jsonl`: >= 6 lines tagged `RP-070` across >= 2 sources.
6. `lit/screening-C09.csv`: one row per candidate decision with `claim_reason` C09-R1.
7. `git status --short` shows changes only in the three C09 lit files and `specs/rp-07*`/`specs/rp-126-*`.
