# Quickstart: validate RP-084 (C12-R3)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C12.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C12-R3'][0];print(len(r['links']),len(r['contrary']),[l['work_key'] for l in r['links'] if l.get('merged_from') and l.get('directness')=='direct'],'no_direct_search' in r)"`
   Expected: links >= 4; contrary >= 2 plus merged contrary entries; either a merged direct link or
   `no_direct_search` True.
2. Merged items carry `revision` 3, `merged_from`, `music_domain`, `directness` (`scout_directness` where changed),
   `review_status`.
3. sha256 of each merged item's `docs/pdf/` file equals `cache_sha256`.
4. Note <= 4 sentences and names the idempotent-retry alternative.
5. Counted links unchanged: 4, 0 direct; report says "direct pending re-review" if any merged item is direct.
6. Screening rows with `claim_reason` C12-R3 (6 decisions); search-log lines tagged `RP-084`.
7. `git status --short`: only the three C12 lit files and `specs/rp-084-*`.
