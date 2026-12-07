# Quickstart: validate RP-073 (C09-R4)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C09.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C09-R4'][0];print(len(r['links']),len(r['contrary']),[l.get('merged_from') for l in r['links']+r['contrary']],'no_direct_search' in r)"`
   Expected: 3 `scout-repro` entries in total; `links` grows by the number of candidates placed there. Report counts as
   "counted N + merged pending M" (counted = matrix-counted links only; ReproZip and Docker are in `links` but not
   counted).
2. Recompute sha256 of the three `docs/pdf/` files; equal to `cache_sha256`.
3. Note: <= 4 sentences; names Guercio or Boutard; ReproZip not used as support.
4. `lit/search-log-C09.jsonl`: >= 6 lines tagged `RP-073` over >= 2 sources.
5. `lit/screening-C09.csv`: 3 rows with `claim_reason` C09-R4 from this feature.
6. `git status --short`: only the three C09 lit files and `specs/rp-07*`, `specs/rp-126-*`.
