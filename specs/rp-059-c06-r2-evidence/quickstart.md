# Quickstart: validate RP-059 (C06-R2)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C06.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C06-R2'][0];print(len(r['links']),[l.get('directness') for l in r['links']],'no_direct_search' in r)"`
   Expected: links >= 3; either a `direct` entry (music) or `no_direct_search` True.
2. Snell et al. (`arxiv:2408.03314`) appears exactly once in C06-R2 (links), with `merged_from` naming both scouts.
3. Each merged item: `revision` 3, `merged_from`, `review_status` "awaiting re-review", `halves` set; sha256 of its
   `docs/pdf/` file equals `cache_sha256`.
4. `lit/screening-C06.csv` has one decision row per candidate work (6) with `claim_reason` C06-R2; drops and
   "excluded: redundant" carry a reason.
5. Argument note: <= 4 sentences; names the strongest contrary result and the oracle-location limit.
6. `git status --short`: only the three C06 lit files and `specs/rp-059-*` changed by this feature.
