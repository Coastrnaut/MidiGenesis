# Quickstart: validate RP-083 (C12-R2)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C12.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C12-R2'][0];print(len(r['links']),sum(1 for l in r['links'] if l.get('merged_from')),'no_direct_search' in r)"`
   Expected: links >= 4 (3 before plus merged); merged count equals `verification.md`; `no_direct_search` True only
   if no merged item is direct.
2. Merged items carry `revision` 3, `merged_from`, `music_domain`, `directness`, `review_status`.
3. sha256 of each merged item's `docs/pdf/` file equals `cache_sha256`.
4. Note <= 4 sentences, names FairServe or another contrary work.
5. Report states counted 2 + merged N; no claim of closure.
6. Screening rows with `claim_reason` C12-R2; search-log lines tagged `RP-083`.
7. `git status --short`: only the three C12 lit files and `specs/rp-083-*`.
