# Tasks: Evidence C08-R2 (RP-067)

**Input**: Design documents from `specs/rp-067-c08-r2-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: second of the four C08 evidence features (after RP-066 T009); all edit `docs/lab/paper/evidence/literature/C08.json`
sequentially. Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/evidence/literature/C08.json` to the scratchpad `sk-c08/C08.before-rp067.json` (read-only reference) and confirm the JSON parses
- [X] T002 Confirm `docs/pdf/repro-mirdata-ismir2019.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R2.json`

## Phase 2: Foundational

- [X] T003 Resolve Bittner et al. 2019 (mirdata) identity via DataCite/Zenodo (DOI 10.5281/zenodo.3527749; record 3527750; title, authors, ISMIR 2019 pp. 99-106) and OpenAlex (bearer header, `select=` fields); record a concept vs version DOI difference if found; append the queries to `docs/lab/paper/evidence/literature/search-log-C08.jsonl`

## Phase 3: User Story 1 - Counted support kept (P1)

**Goal**: three counted links unchanged. **Independent test**: quickstart step 1 shows at least `C08-R2 3 1`.

- [X] T004 [US1] In `docs/lab/paper/evidence/literature/C08.json` reason C08-R2, confirm the three existing links (Raffel and Ellis 2016 direct; Huang and Yang 2020 and Fradet et al. 2023 indirect) and two contrary entries are unchanged and match `docs/lab/paper/claim-evidence-matrix.csv`; change nothing

## Phase 4: User Story 2 - Candidate verified and merged (P1)

**Goal**: mirdata verified and merged or dropped. **Independent test**: quickstart step 2.

- [X] T005 [US2] Extract text of `docs/pdf/repro-mirdata-ismir2019.pdf` to the scratchpad and read the locator (Sec. 4.2, pp. 101-102, Figs. 3-5); confirm the finding (missing iKala time stamps inferred five ways; choice changes melody metrics); note any discrepancy
- [X] T006 [US2] If T002, T003 and T005 pass: append the candidate to C08-R2 `links` in `docs/lab/paper/evidence/literature/C08.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-repro"`, `directness` "indirect", `limitations` keeping "audio annotation files, not MIDI"; fill empty identity fields only with resolved values; skip if already present under C08-R2
- [X] T007 [US2] Write one row to `docs/lab/paper/evidence/literature/screening-C08.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C08-R2)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged links. **Independent test**: quickstart step 3.

- [X] T008 [US3] Rewrite C08-R2 `argument_note` in `docs/lab/paper/evidence/literature/C08.json`: at most 4 sentences; Raffel and Ellis make onsets and beats computable from tick and tempo; Huang and Yang, and Fradet et al. show the timing encoding decides what metrical information is explicit; mirdata (unreviewed) as an audio-annotation analogy for why stored timing matters; keep the metrical-level concession

## Phase 6: Polish

- [X] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-067-c08-r2-evidence/contracts/reason-evidence.md`; confirm reasons C08-R1, R3 and R4 are byte-identical to the T001 snapshot
- [X] T010 Record the outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-066 T009 → T001-T003 → US1 (T004) → US2 (T005-T007) → US3 (T008) → T009-T010. RP-068 starts after T009.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US1 + US2 (verified merge). US3 follows in the same pass over C08-R2.

## Phase 7: Convergence

- [X] T011 Lead: independently re-review the revision-3 mirdata (Bittner et al. 2019) link in C08-R2 (identity incl. concept vs version DOI, locator Sec. 4.2 pp. 101-102, directness indirect as an audio-annotation analogy) and rerun `tools/integrate.py` so `docs/lab/paper/claim-evidence-matrix.csv` reflects the verdict per FR-010 (partial) — done: lit/review-round3-C08.json (mirdata supports; version DOI fixed in 213f6491) and review-round4-C08.json (partial); matrix row shows independent-review-round4-C08 partial; ledger RP-067 done c984103d

## Phase 8: Convergence

- [X] T012 Apply review-round3-C08.json to the mirdata link in C08-R2: keep the concept DOI as work_key, add `doi_version` 10.5281/zenodo.3527750, locator "Sec. 4.2 (pp. 101-102), Figs. 3-6" per FR-005, review R2 (partial)
- [X] T013 Rewrite the C08-R2 argument_note mirdata sentence: name the clause it supports (what timing is stored explicitly decides what tools agree on), keep "likely" hedged as the authors' inference, remove "unreviewed" per FR-007, review R2 (partial)

## Phase 9: Convergence

- [X] T014 Verify (Crossref/OpenAlex identity, sha256 of docs/pdf copy, Table 5 and footnote 3 read) and merge Beyer and Dai 2024 into C08-R2 `contrary` (13.63% duration, 3.04% missing, 4.64% extra, 3.41% staff errors for MuseScore 4.0 score MIDI) with `merged_from: "redteam-RP-145"`, `revision: 3`, `review_status: "awaiting re-review"`; correct the C08 `gaps` sentence that no such study exists per RP-145 redteam C08-R2 missed_contrary (missing)
- [X] T015 Decide whether Beyer and Dai Table 5 also counts as a direct (partial) link for the narrowed onset/pitch clause, record the decision and its limits per FR-001/FR-002 (partial)
- [X] T016 Verify and merge Borovik 2026 (Sec 3.1, 3.3.1, 3.3.6: duplicated, zero-duration and unpaired notes) into C08-R2 `contrary` per RP-145 redteam C08-R2 missed_contrary (missing)
- [X] T017 Answer the cherry-picking finding (Raffel Sec 2.3 cited for support, Sec 4.2 measurement only as contrary) in `redteam_response` and the Raffel link per RP-145 redteam C08-R2 cherry_picking (partial)
- [X] T018 Stop counting mirdata for C08-R2 (context only) and limit Pop Music Transformer to the encoding clause; update the argument_note per RP-145 redteam C08-R2 overstated_links (contradicts)
- [X] T019 Resolve the directness dispute on the Raffel R2 link (format statement; measurement shows failures): relabel the support link indirect with a directness_note per RP-145 redteam C08-R2 directness_disputes / FR-002 (contradicts)
- [X] T020 Record the base-rate answer (2 supports are unmeasured chapters; measured duration loss now named) in `redteam_response` per RP-145 redteam C08-R2 base_rate_comment (partial)
- [X] T021 Apply verdict "narrow": rewrite `revised_text` so tick timing fixes onset order and computable onsets/beat grid only, with durations, metre and metrical level conceded and the 13.63% duration loss named; add `wording_log` per RP-145 redteam C08-R2 verdict (partial)
- [X] T022 Answer must_answer plainly: no MIDI export/re-import was run, so there is no measured onset, duration or metre agreement to compare with 13.63%; X5 is MGL-only (21/44) per RP-145 redteam C08-R2 must_answer (missing)
- [X] T023 Log lookups in `lit/search-log-C08.jsonl`, screening rows in `lit/screening-C08.csv`; rewrite argument_note (4 sentences or fewer) and validate C08.json per FR-007/FR-008 (partial)

## Phase 10: Convergence

- [X] T024 Correct the Beyer and Dai 2024 C08-R2 link: replace "0.00 for MusicXML" with the authors' MusicXML-derived tokenization ("Ours": 2.64 missing, 0.40 extra, 3.72 duration, 0.01 staff, 1.54 stem); note that missing/extra mixes pitch and onset errors, so it supports only the duration clause; add `source_url` https://arxiv.org/pdf/2410.00210 after verifying the cached copy per review-round4-C08.json links C08-R2 Beyer (contradicts)
- [X] T025 Correct the Beyer and Dai C08-R2 contrary: same Table 5 fix, and state in its bearing that it opposes the original reading (tick timing preserves notated timing), which the narrowed reason disclaims per review-round4 contrary_reviews C08-R2 Beyer (contradicts)
- [X] T026 Correct the Borovik C08-R2 contrary (208 score files are MuseScore exports; 94 performance files are not) per review-round4 contrary_reviews C08-R2 Borovik (partial)
- [X] T027 Rewrite the C08-R2 argument_note: "against 3.72% for the authors' MusicXML-derived tokenization"; "(direct; one exporter, one reconstruction)"; the onset clause rests on Raffel and Ellis (format statement), not on a measurement per review-round4 argument_notes C08-R2 (contradicts)
- [X] T028 Record mirdata as partial (round-4 verdict) in the link notes; add `answer_type` codes to C08-R2 `redteam_response` and correct the response that repeats the 0.00 misreading per review-round4 links mirdata / redteam_coverage (partial)
- [X] T029 Fix the Beyer and Dai rows in `lit/screening-C08.csv` (no 0.00 claim) and check every C08-R2 link for source_url/access/cache_sha256 per review-round4 claims / reconcile brief "Never break counting" (contradicts)
