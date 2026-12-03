# Tasks: Evidence C19-R4 (RP-113)

**Input**: specs/rp-113-c19-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c19-r4-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c19/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C19.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [ ] T001 Write a pre-merge snapshot of all four reasons and claim-level fields (C19-R4 counted 3, direct 2; no contrary) to sk-c19/before-rp113.json from lit/C19.json
- [ ] T002 [P] List the 3 candidates from lit/candidates/scout-eval/C19-R4.json with work_key, cache_file, cache_sha256, locator, verdict_proposed, directness and the statistic to check in sk-c19/r4-candidates.txt

## Phase 2: Foundational (blocking)

- [ ] T003 Re-read lit/C19.json just before editing; confirm the lead has said "proceed" and that only C19-R4 will be touched, in lit/C19.json
- [ ] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C19-R4 link (Ritchie, Peeperkorn et al., Madison and Schiolde); log the result in sk-c19/r4-candidates.txt

## Phase 3: User Story 1 - C19-R4 rests on several music-measured studies (P1)

Goal: verified, music-measured links beside Ritchie, Peeperkorn et al. and Madison and Schiolde.

Independent test: quickstart.md steps 1, 2, 4 and 7.

- [ ] T005 [P] [US1] Verify identity of O'Toole and Horvat (Crossref 10.1140/epjds/s13688-023-00377-7; OpenAlex W4319879122; arXiv 2206.07754 recorded), Zioga et al. (Crossref 10.1038/s41598-024-70027-z; OpenAlex W4401632680) and Albury et al. (Crossref 10.3389/fpsyg.2023.1175682; OpenAlex W4388702007); log each lookup with notes starting "RP-113" in lit/search-log-C19.jsonl
- [ ] T006 [P] [US1] Recompute sha256 of docs/pdf/epjds2023-novelty.pdf (f2bdd22d...), docs/pdf/scirep2024-liking-creativity.pdf (1e3934d5...) and docs/pdf/fpsyg2023-liking-predictability.pdf (cb20ba6c...) and record the comparison in specs/rp-113-c19-r4-evidence/verification.md
- [ ] T007 [US1] Read O'Toole and Horvat Sec. 1 (p. 3) and Sec. 6 with Figs. 5-6 (pp. 14-15): confirm Billboard Hot 100 1974-2013 and the rise-then-decline relation of success with novelty relative to genre and year; record modality (audio features and lyrics) in specs/rp-113-c19-r4-evidence/verification.md
- [ ] T008 [US1] Read Zioga et al. Abstract and Results (p. 7): confirm 40 non-musicians, IDyOM-derived probabilities and the quadratic effect F(1,39)=21.97; record modality (symbolic note probabilities) in specs/rp-113-c19-r4-evidence/verification.md
- [ ] T009 [US1] Read Albury et al. Abstract, Results and Fig. 4 (pp. 5-6): confirm the quadratic-over-linear fit of liking on rated predictability and the context effect; record in specs/rp-113-c19-r4-evidence/verification.md
- [ ] T010 [US1] Merge each passing candidate into reasons[C19-R4].links (or contrary with a bearing if the read finding is a monotonic positive novelty-value relation) keeping all scout fields and adding "revision": 3, "merged_from": "scout-eval", "music_domain": true, directness "direct" and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; state the non-monotonic relation in each counterevidence field and correct any mismatched statistic, in lit/C19.json
- [ ] T011 [US1] Add one screening row per candidate (7 columns; stage full_text; reason starting "RP-113:"; claim_reason C19-R4), including any drop, to lit/screening-C19.csv

## Phase 4: User Story 2 - The relation between novelty and value is conceded, not denied (P1)

Goal: the note concedes the non-monotonic relation and states the proxy and novelty-meaning limits.

Independent test: quickstart.md step 3; contract item 4.

- [ ] T012 [US2] Rewrite reasons[C19-R4].argument_note in 4 sentences or fewer (research R5): (1) Ritchie and Peeperkorn et al.; (2) music measurements: Madison and Schiolde and the merged studies; (3) concession: novelty is related to liking and success but non-monotonically, so it cannot rank merit; (4) limits: liking and chart success are proxies, and only O'Toole and Horvat measure novelty against a reference set; remove the "No counterevidence ... was found" sentence; create argument_note_revision = 4, in lit/C19.json
- [ ] T013 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature, and that the note never calls liking or success "merit"; fix if not, in lit/C19.json

## Phase 5: Polish

- [ ] T014 Check that every lookup from T005-T011 appears in lit/search-log-C19.jsonl and every candidate in lit/screening-C19.csv
- [ ] T015 Validate the JSON (parse), the CSV (7 columns on every row) and the unchanged other reasons and claim-level fields, including `gaps` (diff against sk-c19/before-rp113.json), for lit/C19.json and lit/screening-C19.csv
- [ ] T016 Run quickstart.md steps 1-7 and append the counts ("counted 3 + merged pending M", dropped), the needed `gaps` update and the ledger baseline mismatch (2/1 versus 3/2) for the lead under a "Results" heading in specs/rp-113-c19-r4-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on the merges) → Polish.
- Within US1: T005 and T006 in parallel; T007-T009 need T006 and can run in parallel with each other; T010 needs T005-T009.

## Parallel example

- T005 and T006 together; then T007, T008 and T009 together (different PDFs, one verification table appended per row).

## Implementation strategy

MVP: US1 (verified merges). Then US2 (note). Stop at "implemented, awaiting re-review"; the lead re-reviews, counts and
runs tools/integrate.py.
