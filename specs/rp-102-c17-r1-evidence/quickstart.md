# Quickstart: validate RP-102 (C17-R1)

Run from `C:/GIT/MidiGenesis` after Phase B.

1. JSON parses and shows the reason:
   `python -I -c "import json;d=json.load(open('docs/lab/paper/evidence/literature/C17.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C17-R1'][0];print(len(r['links']),len(r['contrary']),type(r.get('no_direct_search')).__name__)"`
   Expected: links 4 + merged supports (5 if StructureNet merged), contrary 3 + merged contrary (4 if NotaGen merged),
   `str`.
2. Merged items carry `revision` 3, `merged_from`, `music_domain`, `verification`, `review_status` "awaiting re-review".
3. For each merged item, recompute sha256 of its `docs/pdf/` file and compare with `cache_sha256`: equal.
4. Directness of doi:10.5281/zenodo.4245389, doi:10.1109/tmm.2022.3161851, doi:10.1109/taslp.2022.3178203 is
   `indirect` (matches `claim-evidence-matrix.csv`).
5. Argument note: <= 4 sentences; names Museformer and NotaGen; de Berardinis credited with multi-level structure only.
6. `lit/search-log-C17.jsonl`: >= 6 lines tagged `RP-102` across >= 2 sources.
7. `lit/screening-C17.csv`: one row per candidate decision with `claim_reason` C17-R1.
8. `specs/rp-102-c17-r1-evidence/trace.md` lists every changed field.
9. `git status --short` shows changes only in the three C17 lit files and `specs/rp-10[2-5]-*`/`specs/rp-134-*`.
