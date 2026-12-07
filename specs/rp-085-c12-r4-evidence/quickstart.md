# Quickstart: validate RP-085 (C12-R4)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C12.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C12-R4'][0];print(len(r['links']),sum(1 for l in r['links'] if l.get('merged_from')))"`
   Expected: links >= 5 (5 before plus merged); merged count equals `verification.md`.
2. Merged items carry `revision` 3, `merged_from`, `music_domain`, `directness`, `review_status`.
3. sha256 of each merged item's `docs/pdf/` file equals `cache_sha256`.
4. Note <= 4 sentences and names at least one contrary work or alternative (contract algorithms).
5. Counted links unchanged: 4, 2 direct.
6. Screening rows with `claim_reason` C12-R4 (4 decisions); search-log lines tagged `RP-085`.
7. `git status --short`: only the three C12 lit files and `specs/rp-085-*`.
