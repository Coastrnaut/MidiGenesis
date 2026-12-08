# Tasks: Evidence C07-R1 (RP-062)

**Input**: Design documents from `specs/rp-062-c07-r1-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: RP-062 runs first of the four C07 evidence features; all edit `docs/lab/paper/evidence/literature/C07.json` sequentially.
Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot the current `docs/lab/paper/evidence/literature/C07.json` to the scratchpad `sk-c07/C07.before-rp062.json` (read-only reference; not in the repository), confirm the JSON parses, and re-derive the C07-R1 baseline (links, counted per `docs/lab/paper/claim-evidence-matrix.csv`)
- [X] T002 Confirm `docs/pdf/arxiv-1402.2237.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/evidence/literature/candidates/scout-contra/C07.json` (expected f392e0c2...)

## Phase 2: Foundational

- [X] T003 Resolve Bailis et al. 2014 identity via Crossref (DOI 10.14778/2735508.2735509) and OpenAlex (bearer header, `select=` fields; record the OpenAlex ID); append both queries to `docs/lab/paper/evidence/literature/search-log-C07.jsonl` as {date, source, query, filters, returned, examined, notes} with notes starting "C07-R1"

## Phase 3: User Story 1 - Stale-detection evidence intact (P1)

**Goal**: >= 3 counted links, 1 direct (SeraEdit), MOODS partial. **Independent test**: quickstart step 1 and the matrix rows.

- [X] T004 [US1] Check C07-R1 links in `docs/lab/paper/evidence/literature/C07.json` against the matrix: Kung-Robinson, Berenson, Gray 1981, SeraEdit counted; MOODS partial; change no link field; record any mismatch for the lead
- [X] T005 [US1] If the C07-R1 `note` does not yet say that SeraEdit's 20 stale cases are constructed fingerprint mismatches and that MOODS is partial for R1, append one dated sentence saying so in `docs/lab/paper/evidence/literature/C07.json`

## Phase 4: User Story 2 - Contrary candidate merged (P1)

**Goal**: Bailis et al. verified and merged or dropped. **Independent test**: quickstart step 2.

- [X] T006 [US2] Read the locator (Abstract; Sec 1; Sec 6, TPC-C) in `docs/pdf/arxiv-1402.2237.pdf` and confirm the finding (serializability sufficient but often unnecessary; invariant confluence keeps most TPC-C invariants without coordination; 25-fold New-Order throughput gain); note any discrepancy (FR-011: open-access copy only; any quote under 15 words)
- [X] T007 [US2] If T002, T003 and T006 pass: append the candidate to C07-R1 `contrary` in `docs/lab/paper/evidence/literature/C07.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-contra"`, empty `openalex` filled only with the resolved ID; skip if the work_key is already present
- [X] T008 [US2] Write one row to `docs/lab/paper/evidence/literature/screening-C07.csv` (work_key doi:10.14778/2735508.2735509, title, 2014, stage full_text, decision include|exclude, reason, claim_reason C07-R1)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged links. **Independent test**: quickstart step 3.

- [X] T009 [US3] Rewrite C07-R1 `argument_note` in `docs/lab/paper/evidence/literature/C07.json`: at most 4 sentences; Kung-Robinson and Berenson establish commit-time validation against the read state, Gray adds version addressing; SeraEdit shows it in an LLM music editor on constructed cases; concede granularity, the pipeline's 34/110 refusals and merging alternatives, citing Bailis et al. as the principled source of over-refusal; no MOODS as evidence, no repository experiment; quotes under 15 words (FR-011)

## Phase 6: Polish

- [X] T010 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-062-c07-r1-evidence/contracts/reason-evidence.md`; confirm reasons C07-R2..R4 are byte-identical to the T001 snapshot
- [X] T011 Record the outcome (merged or dropped, direct count) for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T003 → US1 (T004-T005) → US2 (T006-T008) → US3 (T009) → T010-T011. RP-063 starts after T010.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US2 (the only new evidence). US1 is a consistency check; US3 closes the reason.

## Phase 7: Convergence

- [X] T012 Lead: independent re-review of the merged Bailis et al. 2014 contrary entry (revision 3, merged_from scout-contra) and the dated note sentence in C07-R1 of `docs/lab/paper/evidence/literature/C07.json`, then rerun `docs/lab/paper/tools/integrate.py`; feature state until then: implemented, awaiting re-review per FR-010 (missing; owned by the lead) — done: lit/review-round3-C07.json contrary_reviews (Bailis et al. 2014 'yes, with one nuance'; identity, hash and locators verified) and node_review

## Phase 8: Convergence

- [X] T013 Remove `rebuttal_hint` from the Bailis et al. 2014 entry in C07-R1 `contrary` of `docs/lab/paper/evidence/literature/C07.json` (X4 deviation 7: edits replace the whole score, so the stale check is whole-workspace granularity) and record the concession that false refusals of stale-but-disjoint proposals are unmeasured, per review-round3-C07.json contrary_reviews[0] (contradicts)
- [X] T014 Replace the Bailis sentence of C07-R1 `argument_note` with the reviewer's analogy wording (whole-state check can refuse concurrent changes whose merged result keeps every invariant), staying at 4 sentences, per review-round3-C07.json argument_notes C07-R1 (partial)
- [X] T015 Reword the Bailis `entailment` and `bearing` in `docs/lab/paper/evidence/literature/C07.json` as an analogy matching I-confluence (merged states keep their invariants; the paper studies coordination, not refusal) and add a `lead_fix` marker, per review-round3-C07.json contrary_reviews[0] (partial)
- [X] T016 Add to the C07-R1 Agrawal et al. 1987 contrary `bearing` the balance point that optimistic control did best at low, interactive load (Sec 7), closer to a single-owner workspace, with a `lead_fix` marker, per review-round3-C07.json contrary_reviews[1] (partial)
- [X] T017 Lead: re-check the round-3 fixes in C07-R1, then rerun `docs/lab/paper/tools/integrate.py` (missing; owned by the lead) — done: lit/review-round4-C07.json and review-round5-C07.json (closure: C07 can close), fixes 72ebf06c; ledger RP-062 done ac8ee31f

## Phase 9: Convergence

- [X] T018 Verify (identity via Crossref/DataCite, sha256 of docs/pdf/zenodo-23439870-byte-interval-mediation.pdf, Sec 5.2 Table 3 and Sec 5.3 read) and merge Pinckard 2026 into C07-R1 `contrary` of docs/lab/paper/evidence/literature/C07.json (merged_from "redteam-RP-144", revision 3, review_status "awaiting re-review"), stating that 78 of the 108 coarse refusals also occur under exact matching (excess 30/144) and that file validation refused the semantic counterexample, per redteam-C07 R1 missed_contrary[0] (missing)
- [X] T019 Verify and merge de Jesus et al. 2023 (docs/pdf/2310.04269.pdf, Sec 5.1: 33 of 99 units with semantic interference without textual conflict; curated sample, not a prevalence) into C07-R1 `contrary`, bearing on the draft-branch merge path, per redteam-C07 R1 missed_contrary[1] (missing)
- [X] T020 Verify and merge Gomez Ferro and Yabandeh 2012 (docs/pdf/2405.18393.pdf, Sec 2: write-write checks admit write skew and unnecessarily abort serializable histories) into C07-R1 `contrary`, per redteam-C07 R1 missed_contrary[2] (missing)
- [X] T021 Record Tang et al. 2024 (TODS, no OA full text) as an unverified lead not merged, with a screening row in docs/lab/paper/evidence/literature/screening-C07.csv, per redteam-C07 R1 missed_contrary[3] (missing)
- [X] T022 State the write-skew limit of first-committer-wins next to Berenson et al. in C07-R1 `argument_note` (and for the argument node), per redteam-C07 R1 cherry_picking[0] (partial)
- [X] T023 Mark SeraEdit's R1 entailment/directness_scope as "check fires on constructed fingerprint mismatches; no real intervening commit observed in any music system" per redteam-C07 R1 overstated_links[0] and directness_disputes[0] (partial)
- [X] T024 Concede in C07-R1 that X4 stale refusals (80/80) are whole older scores at whole-branch granularity and show the check fires, not track/note-grain detection, per redteam-C07 R1 overstated_links[1] (partial)
- [X] T025 Answer must_answer from the shipped code (src/workspace/service.cpp stale check compares the whole branch-head token): a proposal whose own track is current but whose harmony changed by an intervening commit on the same branch is refused; disjoint valid proposals are refused too; the false-refusal rate is unmeasured; merged draft branches are compared per item (src/workspace/merge_conflicts.cpp) so semantic interference can pass there, per redteam-C07 R1 must_answer and strongest_counterargument (missing)
- [X] T026 Answer the base-rate comment: log the red-team corpus verification queries (Crossref/DataCite identity checks) in docs/lab/paper/evidence/literature/search-log-C07.jsonl and add screening rows for the merged works in docs/lab/paper/evidence/literature/screening-C07.csv, per redteam-C07 R1 base_rate_comment (missing)
- [X] T027 Apply verdict narrow: replace C07-R1 `revised_text` with the red team's proposed wording adapted to the code facts, set status, log the old text in the claim's `wording_log`, rewrite `argument_note` from counted links only, per redteam-C07 R1 verdict/proposed_wording (contradicts)
- [X] T028 Write C07-R1 `redteam_response` (list of {finding, response, action}) covering every R1 audit item, the verdict, must_answer and the claim-level strongest counterargument, then validate docs/lab/paper/evidence/literature/C07.json parses, per brief (missing)

## Phase 10: Convergence

- [X] T029 Set `review_status` to "reviewed (review-round4-C07)" on the C07-R1 entries the round-4 review verified (SeraEdit link; Pinckard, de Jesus, Gomez Ferro contrary) in docs/lab/paper/evidence/literature/C07.json, per review-round4-C07 claim_wording.record_fixes[4] (partial)
- [X] T030 Add `answer_type` (a/b/c/d per the brief legend) to every C07-R1 `redteam_response` item, per reconcile-brief answer codes (missing)
- [X] T031 Record in C07-R1 note that the round-4 review confirmed the approval path (document_bridge approve carries the proposal's base token, so a stale approval is refused) and that MOODS stays partial for R1, per review-round4-C07 argument_notes[0] and links[1] (missing)

## Phase 11: Convergence

- [X] T032 Replace the stale status strings on C07-R1 in docs/lab/paper/evidence/literature/C07.json: redteam_response[0] action '(revision 3, awaiting re-review)' -> '(revision 3; reviewed in review-round4-C07)', and append a 'reviewed (...)' suffix to the four link/contrary `change` fields that still say 'needs independent re-review', logging each previous wording in `wording_log`, per review-round5-C07 W9 and redteam_response_audit.issues[1] (partial)
