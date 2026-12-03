# Tasks: Evidence C20-R1 (RP-114)

**Input**: specs/rp-114-c20-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c20-r1-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`<scratch>/sk-c20/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C20.json). No git writes.
RP-114..RP-117 edit the same file: run their edit tasks serially, re-reading the file each time.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Write a pre-merge snapshot of all four C20 reasons and claim-level fields (C20-R1: counted 3, all direct; Gundersen, Boettiger partial; contrary Bouthillier, Atil) to sk-c20/before-rp114.json from lit/C20.json
- [X] T002 [P] List the 6 candidates (4 from lit/candidates/scout-repro/C20-R1.json; Trisovic and Chen from lit/candidates/scout-contra/C20.json, target_reason C20-R1) with work_key, cache_file, cache_sha256, locator, verdict_proposed, directness in sk-c20/r1-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Confirm the lead's "proceed", re-read lit/C20.json and touch only the C20-R1 object in lit/C20.json
- [X] T004 Duplicate check: compare each candidate's DOI, arXiv id and title with every C20-R1 link and contrary entry; record that doi:10.1038/s41597-022-01143-6 (Trisovic) is already a counted link and is skipped (Clarifications), in sk-c20/r1-candidates.txt

## Phase 3: User Story 1 - C20-R1 keeps verified support and gains checked candidates (P1)

Goal: every candidate decided against the narrowed R1 text (support, scope-bounding contrary, off-reason, skipped).

Independent test: quickstart.md steps 1, 2, 4, 5 and 7.

- [X] T005 [P] [US1] Verify identity: Crossref for 10.1109/MSR66628.2025.00115, 10.1109/MS.2021.3073045, 10.1145/3510003.3510163, 10.5334/tismir.4; DataCite for 10.5281/zenodo.3527749; OpenAlex for all (bearer header from openalex_key, never printed, per-page at most 10); note arXiv twins 2501.15919, 2104.06020, 2202.02326; log each lookup with notes starting "RP-114" in lit/search-log-C20.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/repro-mirdata-ismir2019.pdf, repro-six-replication-tismir2018.pdf, repro-guix-rb-2501.15919.pdf, repro-reprobuilds-2104.06020.pdf, arxiv-2202.02326.pdf and compare with each cache_sha256; record in specs/rp-114-c20-r1-evidence/verification.md
- [X] T007 [US1] Read the Guix locator (Abstract, Sec. I, Sec. VI-B RQ1, VI-D RQ3) and the Reproducible Builds locator (build timestamps, build paths, Debian status); confirm the 69-91%, >99% and >95% figures; record placement "links", directness "indirect", music_domain false, residual failure sources as limitations, in specs/rp-114-c20-r1-evidence/verification.md
- [X] T008 [US1] Read the mirdata locator (Sec. 4.1, Fig. 2; Sec. 4.2, Figs. 3-5); if it shows differing dataset copies or loaders changing results with code fixed, record placement "contrary" (scope-bounding, data failure that environment pinning does not address), directness "direct", music_domain true; otherwise exclude; in specs/rp-114-c20-r1-evidence/verification.md
- [X] T009 [US1] Read the Six et al. locator (Sec. 1, Sec. 3.1, Tables 2-3, Sec. 5); record "excluded from R1: off-reason (undocumented details and differing tools; see RP-115/RP-117)" unless it shows a dependency or environment failure, in specs/rp-114-c20-r1-evidence/verification.md
- [X] T010 [US1] Read the Chen et al. locator (Sec. 1, Sec. 3.3); confirm 99.16% vs 98.64% and 48 of 2,500 inconsistent predictions; record placement "contrary" (library/GPU nondeterminism, excluded by R1's text), directness "indirect", music_domain false, record-and-replay remedy noted, in specs/rp-114-c20-r1-evidence/verification.md
- [X] T011 [US1] Merge each passing candidate into reasons[C20-R1].links or .contrary per T007-T010, keeping all scout fields and adding "revision": 3, "merged_from" ("scout-repro" or "scout-contra"), "music_domain" and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}; keyed by published DOI with the read arXiv version in "version", in lit/C20.json
- [X] T012 [US1] Add one screening row per candidate (7 columns work_key,title,year,stage,decision,reason,claim_reason; stage full_text; reason starting "RP-114:" with placement and verification result; claim_reason C20-R1), including the Trisovic skip and the Six et al. exclusion, to lit/screening-C20.csv

## Phase 4: User Story 2 - Directness stays honest (P1)

Goal: labels follow the C20 rule; counted labels unchanged; any relabel logged.

Independent test: quickstart.md step 1; contract item 3.

- [X] T013 [US2] Compare each merged entry's final directness with its scout label and the C20 rule (research.md D3); write any relabel and its reason into verification.notes in lit/C20.json and into specs/rp-114-c20-r1-evidence/verification.md
- [X] T014 [US2] Confirm no `no_direct_search` is added (3 direct counted links) and record in verification.md whether any direct link is from music computing (mirdata only if placed in contrary), in specs/rp-114-c20-r1-evidence/verification.md

## Phase 5: User Story 3 - The argument note concedes the strongest counterevidence (P1)

Goal: a note of at most 4 sentences from counted and merged works only.

Independent test: quickstart.md step 3; contract item 4.

- [X] T015 [US3] Rewrite reasons[C20-R1].argument_note in at most 4 sentences (research.md D5): (1) Trisovic, Pimentel and Samuel measured dependency failures as leading causes; (2) merged rebuild studies (provisional) show pinned environments rebuild reliably, with residual timestamps and paths; (3) concession: pinning leaves nondeterminism (Chen et al.), data-copy effects (mirdata if merged) and seed/data variance (Bouthillier et al.); (4) hence repeatability of the deterministic offline path only, LLM outputs excluded (Atil et al., preprint); create "argument_note_revision": 2, in lit/C20.json
- [X] T016 [US3] Count the note's sentences and check every named work is counted in claim-evidence-matrix.csv or merged by RP-114; fix if not, in lit/C20.json

## Phase 6: Polish

- [X] T017 Check that every lookup from T005 is in lit/search-log-C20.jsonl and every candidate has a row in lit/screening-C20.csv
- [X] T018 Validate lit/C20.json (parses), lit/screening-C20.csv (7 columns on every row) and that C20-R2..R4 and claim-level fields equal sk-c20/before-rp114.json
- [X] T019 Run quickstart.md steps 1-7 and append results ("counted 3 + merged pending M (links a, contrary b)", excluded, skipped) under "Results" in specs/rp-114-c20-r1-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 → US3 → Polish.
- Within US1: T005 and T006 in parallel; T007-T010 need T006; T011 needs T005-T010; T012 after T011.
- The note (T015) depends on all placements.

## Parallel example

- T002, T005 and T006 use different sources and can run together.

## Implementation strategy

MVP: US1 (verified placements). Then US2 (labels) and US3 (note). Stop at "implemented, awaiting re-review"; the lead
re-reviews, counts and runs tools/integrate.py.

## Phase 7: Convergence

- [X] T020 Verify (OpenAlex + DataCite/Crossref identity, sha256 of docs/pdf copy, locator read) and merge Gundersen et al. 2022 (arXiv 2204.07610) and Rahman 2026 (rs-11098237, single-author preprint, illustrative) as C20-R1 contrary entries with merged_from "redteam-RP-157", revision 3, review_status "awaiting re-review" per FR-005 and RP-157 R1 missed_contrary (missing)
- [X] T021 Verify and merge Ouyang et al. 2025 (10.1145/3697010) and Chen, Zaharia and Zou 2024 (10.1162/99608f92.5317da47) as C20-R1 contrary entries (LLM outputs not re-runnable) per FR-005 and RP-157 claim-level evidence (missing)
- [X] T022 Move Gundersen and Kjensmo 2018 from C20-R1 links to C20-R4 links (documentation gap, mixed) with a change note, and mark Boettiger 2015 as a perspective that does not count, per FR-008 and RP-157 R1 overstated_links (contradicts)
- [X] T023 Rewrite C20-R1 argument_note (revision 3): state the rebuild links are indirect with 9-31% non-identical under full pinning (Malka) and >95% only after removing timestamps and paths (Lamb and Zacchiroli); state Pimentel 4.9-15% and Samuel 879 of 10,388 reproduced; name Gundersen 2022 and the LLM contrary, per FR-010 and RP-157 R1 cherry_picking and directness_disputes (partial)
- [X] T024 Set C20-R1 revised_text from the RP-157 proposed wording with cross-run and cross-machine hashes as a proposal (X1 measured cross-run on one machine only), and add a wording_log entry citing RP-157, per RP-157 R1 proposed_wording and must_answer (partial)
- [X] T025 Add reasons[C20-R1].redteam_response: one {finding, answer_type, response, action} per audit item, verdict, base_rate_comment and must_answer (missing)
- [X] T026 Add screening-C20.csv rows and search-log-C20.jsonl entries for every RP-157 R1 candidate (merged, lead-only Pham 2020) per FR-007 (missing)
- [X] T027 Validate C20.json (parses; R2/R3 unchanged against fix-c20/C20.before.json except R4 gaining Gundersen-Kjensmo), CSV 7 columns, and append the RP-157 results to quickstart.md Results per SC-006 (missing)

## Phase 8: Convergence

- [X] T028 Replace the stale markers in the C20-R1 argument_note ("both are provisional, not yet re-reviewed", "merged entries provisional") with "Malka (indirect) is counted; Lamb and Zacchiroli is a qualifying experience report" and name Gundersen 2022 as a review, per FR-010 and review-round3-C20 argument_notes C20-R1 (partial)
- [X] T029 Relabel C20-R1 contrary Gundersen et al. 2022 (doi:10.48550/arxiv.2204.07610) directness indirect (narrative review, measures nothing), with a change note citing review-round3-C20, per FR-008 (contradicts)
- [X] T030 Make Chen et al. ICSE 2022 and Rahman 2026 directness consistent (both direct: both re-execute seeded research training code) and add venue pages 2202-2214 to Chen, per FR-008 and review-round3-C20 contrary C20-R1 (contradicts)
- [X] T031 Keep Ouyang et al. 2025 and Chen-Zaharia-Zou 2024 indirect for C20-R1 and add a directness_note "direct for the claim-level LLM clause" without relabelling, per FR-008 and review-round3-C20 (partial)
- [X] T032 Reword the Lamb and Zacchiroli link entailment as the qualifying limit half (identical artifacts need deterministic build steps beyond a controlled environment), record reviewer verdict partial / not counted, per FR-005 and review-round3-C20 links C20-R1 (partial)
- [X] T033 Add a cache filename note to the Malka et al. 2025 link (file repro-guix-rb-2501.15919.pdf; the study is nixpkgs), keeping all provenance fields, per FR-004 and review-round3-C20 (partial)
- [X] T034 Re-key the C20-R1 Bouthillier contrary from arxiv:2103.03098 to doi:10.48550/arxiv.2103.03098 (one key for one work, as in R2/R3), per FR-006 and review-round3-C20 contrary C20-R2 housekeeping (partial)
- [X] T035 Validate C20.json (parses; every C20-R1 link keeps source_url/access/cache_sha256; R1 counted set unchanged at Trisovic, Pimentel, Samuel, Malka) and append the round-3 results to quickstart.md and verification.md, per SC-002 and SC-006 (missing)

## Phase 9: Convergence

- [X] T036 Replace "five ways of loading iKala annotations" / "five loading variants" in the C20-R1 mirdata contrary entry (entailment, bearing, verification.locator_read) with "several" (three hop sizes x alignments), per FR-003 and review-round3-C20 links C20-R2 mirdata note (partial)

## Phase 10: Convergence

- [X] T037 Append the round-3 directness_note addition to the Rahman 2026 contrary entry's change field, per FR-004 and review-round4-C20 contrary C20-R1 (partial)
