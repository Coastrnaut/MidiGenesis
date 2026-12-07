# Quickstart: validate RP-060 (C06-R3)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C06.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C06-R3'][0];print(len(r['links']),[c['work_key'] for c in r['contrary']],'no_direct_search' in r)"`
   Expected: links >= 3; contrary includes `arxiv:2408.03314` and `arxiv:2309.10691` if verified; True.
2. Merged items: `revision` 3, `merged_from` "scout-llm", `review_status` "awaiting re-review"; sha256 matches.
3. Search log: >= 6 lines tagged `RP-060 no-direct` across >= 2 sources.
4. Screening: one row per candidate (5) with `claim_reason` C06-R3.
5. Argument note: <= 4 sentences; names a continued-gain contrary item and calls the bound a setting to measure.
6. `git status --short`: only the three C06 lit files and `specs/rp-060-*` changed by this feature.
