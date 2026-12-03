# Quickstart: validate RP-110 (C19-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C19.json',encoding='utf-8'));r=d['reasons'][0];print(r['id'],len(r['links']),[(e['work_key'],e.get('merged_from'),e.get('directness')) for e in r['links']],r.get('no_direct_search'))"`
   should print C19-R1 with merged entries marked `scout-eval` and, if no merged link is measured on music, a
   one-line `no_direct_search`.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain`, `revision: 3` and a `verification` block.
5. `grep RP-110 lit/screening-C19.csv` shows one row per candidate; `grep -c RP-110 lit/search-log-C19.jsonl` is at least
   6 query lines over at least 2 sources (plus identity lookups).
6. Reasons C19-R2..R4 and claim-level fields are unchanged by RP-110 (diff their JSON dumps against the pre-edit
   snapshot in the scratch directory).
7. `specs/rp-110-c19-r1-evidence/verification.md` has one row per candidate.
8. Optional, lead only: `python -I tools/integrate.py` after the re-review.

## Results (2026-12-03)

- Step 1: C19-R1 has 5 links; merged: doi:10.1002/cpe.6544 (indirect, music_domain false) and arxiv:2510.08062
  (indirect, music_domain true), both `merged_from: "scout-eval"`; `no_direct_search` present (one line).
- Step 2: both sha256 values recomputed equal to `docs/pdf`.
- Step 3: argument note 4 sentences; `argument_note_revision` 4; it states plainly that R1 has no direct support.
- Step 4: both merged entries have `music_domain`, `revision: 3` and a `verification` block.
- Step 5: 5 screening rows tagged RP-110 (2 includes, 3 title-stage excludes); 11 search-log lines tagged RP-110
  (2 identity lookups, 1 failed OpenAlex attempt, 6 Crossref and 2 DataCite queries).
- Step 6: reasons C19-R2..R4 and claim-level fields equal to the pre-edit snapshot.
- Step 7: verification.md has one row per candidate.
- Deviation: OpenAlex searches were rate-limited (budget exhausted), so the queries ran on Crossref and DataCite.
- Closure: counted 2 + merged pending 2; dropped 0; counted direct 0. Implemented, awaiting re-review.

## Results (red team RP-156, 2026-12-03)

- Merged contrary (redteam-RP-156, awaiting re-review): Li et al. 2025, Cooper et al. 2025, Basu et al. 2021 (all indirect; identity Crossref/DataCite, sha256 equal, locators read).
- Foscarin et al. relabelled indirect (score diff, not provenance). revised_text narrowed to recorded transformations; argument_note revision 5 (4 sentences); redteam_response 10 items.
- Counted links unchanged: 2 counted (Miles et al., Missier et al.), 0 direct; merged pending: Souza et al., Morreale et al. (links) plus 3 contrary.
- T019 still open: OpenAlex keyed probe returned HTTP 429 on 2026-12-03.

## Results (review-round3-C19, 2026-12-03)

- Morreale et al. moved to C19-R2 contrary (reviewed partial). revised_text takes the review wording; argument_note revision 6 (Souza for lineage queries; recording rests on X1, X4 and code); no_direct_search corrected (5 Crossref + 1 twin check + 2 DataCite, top 10 each).
- source_url added (download sha256 equal) to Li, Cooper, Basu; Li version "arXiv v2"; Foscarin contrary duplicate gets source fields. Counts per review: 3 counted / 0 direct. T019 open (OpenAlex HTTP 429).

## Results (review-round4-C19)

- Morreale answer code d -> c; Souza source_url versioned (2010.00330v3, sha256 equal); Foscarin HAL PDF noted as fetched by browser. R1 stays 3 counted / 0 direct.
