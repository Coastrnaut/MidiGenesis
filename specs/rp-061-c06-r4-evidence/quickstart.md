# Quickstart: validate RP-061 (C06-R4)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C06.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C06-R4'][0];print(len(r['links']),[c['work_key'] for c in r['contrary']],'no_direct_search' in r)"`
   Expected: links >= 3 (5 if both merged); contrary includes `doi:10.1145/3654777.3676450` if verified; True.
2. Merged items: `revision` 3, `merged_from` "scout-hci", `review_status` "awaiting re-review"; sha256 matches.
3. Each merged link's entailment names the kind of check and who judged.
4. Search log: >= 6 lines tagged `RP-061 no-direct` across >= 2 sources; screening: 3 rows with `claim_reason` C06-R4.
5. Argument note: <= 4 sentences; names Kamoi et al. or Shankar et al.
6. `git status --short`: only the three C06 lit files and `specs/rp-061-*` changed by this feature.
