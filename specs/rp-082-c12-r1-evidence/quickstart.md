# Quickstart: validate RP-082 (C12-R1)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. JSON parses and shows the reason:
   `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C12.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C12-R1'][0];print(len(r['links']),len(r['contrary']),sum(1 for l in r['links'] if l.get('merged_from')))"`
   Expected: links >= 5 (5 before plus merged), contrary >= 3, merged count equals the merges in `verification.md`.
2. Every merged item has `revision` 3, `merged_from`, `music_domain`, `directness`, `review_status` "awaiting re-review".
3. For each merged item, the sha256 of its `docs/pdf/` file equals `cache_sha256`.
4. Argument note: <= 4 sentences; names at least one contrary work.
5. Counted links (matrix rows with `counted` True for C12-R1) are unchanged: 4, one direct.
6. `lit/screening-C12.csv` has one row per candidate decision with `claim_reason` C12-R1; `lit/search-log-C12.jsonl`
   lines tagged `RP-082`.
7. `git status --short` shows changes only in the three C12 lit files and `specs/rp-082-*`.
