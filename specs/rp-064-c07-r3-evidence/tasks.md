# Tasks: Evidence C07-R3 (RP-064)

**Input**: Design documents from `specs/rp-064-c07-r3-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: runs after RP-063 (T011 done); edits `docs/lab/paper/evidence/literature/C07.json` sequentially. Phase B starts only after
the lead's "proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/evidence/literature/C07.json` to the scratchpad `sk-c07/C07.before-rp064.json`, confirm it parses, and re-derive the C07-R3 baseline (5 links; matrix: all counted; MOODS and SeraEdit direct)

## Phase 2: Foundational

- [X] T002 Extract the round-2 C07-R3 comment ("minor revision") from `docs/lab/paper/evidence/literature/review-round2-C07-C08-C09-C20.json` as the compliance test for the argument note (cost = MOODS p. 232 more permissive profiles; 34/110 = whole pipeline; per-patch vs persistent lock caveat)

## Phase 3: User Story 1 - Record internally consistent (P1)

**Goal**: `note` agrees with the directness labels. **Independent test**: quickstart step 1.

- [X] T003 [US1] In `docs/lab/paper/evidence/literature/C07.json` C07-R3 `note`, keep the original rationale and append "Revision 3 (2026-12-03): Gray et al. 1976, Ellis and Gibbs, and Greenberg and Marwood are indirect (concurrency locks, analogy to policy locks); MOODS and SeraEdit are direct (unit protection in score editors, per role or per patch, not persistent user-set locks)."; change no link field and no work key
- [X] T004 [US1] Check the 5 C07-R3 links against `docs/lab/paper/claim-evidence-matrix.csv`; report the `cs542-20Spr`/`cs542-20spr` work-key case mismatch to the lead (do not rename)

## Phase 4: User Story 2 - Argument note follows the reviewer (P1)

**Goal**: cost correctly attributed. **Independent test**: quickstart step 2.

- [X] T005 [US2] Compare C07-R3 `argument_note` in `docs/lab/paper/evidence/literature/C07.json` sentence by sentence with the T002 test and the counted links; keep if compliant (<= 4 sentences), otherwise minimally edit
- [X] T006 [US2] Append a file-check line to `docs/lab/paper/evidence/literature/search-log-C07.jsonl` (source "file", query "C07-R3 argument_note vs review-round2 comment", notes starting "C07-R3" with the outcome kept|edited)

## Phase 5: User Story 3 - Persistent-lock search (P3, optional)

**Goal**: honest gap. **Independent test**: search-log lines tagged C07-R3 exist.

- [X] T007 [US3] Only if the per-worker OpenAlex budget has room after RP-062/RP-063: run at most 6 queries for persistent user-set track or note locks in music editing, log them in `docs/lab/paper/evidence/literature/search-log-C07.jsonl` (notes "C07-R3"), screen hits into `docs/lab/paper/evidence/literature/screening-C07.csv`; otherwise log that the existing 2026-12-03 collaborative-notation queries cover the question

## Phase 6: Polish

- [X] T008 Run quickstart.md steps 1-3 and the contract checks in `specs/rp-064-c07-r3-evidence/contracts/reason-evidence.md`; confirm C07-R1, R2, R4 are byte-identical to the T001 snapshot
- [X] T009 Record the outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T002 → US1 (T003-T004) → US2 (T005-T006) → US3 (T007, optional) → T008-T009. RP-065 starts after T008.
Parallel: T002 and T004 read different files [P-eligible], edits sequential.

## Implementation strategy

MVP = US1 (removes the contradiction). US2 confirms the reviewed note; US3 only if budget allows.

## Phase 7: Convergence

- [X] T010 Lead: independent re-review of the C07-R3 changes in `docs/lab/paper/evidence/literature/C07.json` (note qualified and dated directness sentence, argument note merged to 4 sentences with MOODS p. 232) and the 4 persistent-lock searches; the `cs542-20Spr`/`cs542-20spr` work-key case mismatch with the matrix is left for integrate.py normalisation; then rerun `docs/lab/paper/tools/integrate.py`; feature state until then: implemented, awaiting re-review per FR-007 (missing; owned by the lead) — done: lit/review-round3-C07.json (C07-R3 persistent-lock trail, note, argument note); the cs542 key case is normalised by integrate.py norm_key (lower-case)

## Phase 8: Convergence

- [X] T011 Add the reviewer-proposed one-line `no_direct_search` string to C07-R3 in `docs/lab/paper/evidence/literature/C07.json` (persistent user-set lock sub-question; 4 OpenAlex queries RP-064 plus 2 reviewer queries), per review-round3-C07.json no_direct_search_review C07-R3 and FR-005 (missing)
- [X] T012 Screen arXiv 2609.34994 for C07-R3/R4: identity via OpenAlex (W7214754139); if open access, cache the PDF in `docs/pdf/` with sha256, read the locator, and either add it as a C07-R3 link (revision 3, music_domain true, unreviewed, full link fields) or record the exclusion reason; log queries in `docs/lab/paper/evidence/literature/search-log-C07.jsonl` and a row in `docs/lab/paper/evidence/literature/screening-C07.csv`, per review-round3-C07.json missed_candidates and FR-004/FR-005 (missing)
- [X] T013 Add to C07-R3 `argument_note` that the persistent-lock gap rests on a logged search (RP-064), staying at 4 sentences, per review-round3-C07.json argument_notes C07-R3 (partial)
- [X] T014 Lead: re-check the round-3 C07-R3 fixes and any merged candidate, then rerun `docs/lab/paper/tools/integrate.py` (missing; owned by the lead) — done: lit/review-round4-C07.json and review-round5-C07.json (closure), fixes 45c6ae69 and 72ebf06c; ledger RP-064 done ac8ee31f

## Phase 9: Convergence

- [X] T015 Verify (DataCite 10.48550/arXiv.2606.22528, sha256 of docs/pdf/2606.22528.pdf, Abstract read) and merge Governance Decay 2026 into C07-R3 `contrary` of docs/lab/paper/evidence/literature/C07.json (merged_from "redteam-RP-144", revision 3, awaiting re-review), and state from the code that MidiGenesis locks are enforced at commit by the workspace (src/workspace/service.cpp lock check; src/mgl/transaction.cpp replaceRegion), not by instruction to the model, per redteam-C07 R3 missed_contrary[0] and must_answer (missing)
- [X] T016 Merge Pinckard 2026 into C07-R3 `contrary` as grain-dependent refusal evidence by analogy (30 extra refusals of 144 at coarse grain), per redteam-C07 R3 missed_contrary[1] (missing)
- [X] T017 Record Tang et al. 2024 (TODS, no OA) as unverified lead for C07-R3 in screening-C07.csv, per redteam-C07 R3 missed_contrary[2] (missing)
- [X] T018 Add the Greenberg and Marwood interface-cost finding (waiting for locks makes the interface jerky and unresponsive; coarse grain forces serial turn-taking; docs/pdf/greenberg1994.pdf sha256 re-checked, 'Groupware and Locking' read) as a contrary entry, per redteam-C07 R3 cherry_picking[0] (partial)
- [X] T019 Relabel SeraEdit for C07-R3 as partial (per-patch declared scope, not a lock against other actors) and move its locality measurement to the new R4; keep MOODS direct with a rebuttal (per-part permission profiles are policy locks on parts enforced by the editor against other performers, the same kind as MidiGenesis's person-set locks) and a directness_scope, per redteam-C07 R3 overstated_links[0] and directness_disputes[0] (contradicts)
- [X] T020 Concede that X4 locked refusals (80/80) show the refusal path fires and that false refusals under locks are untested (fixed class order), per redteam-C07 R3 overstated_links[1] (partial)
- [X] T021 Answer the base-rate comment (11 opposes / 27 supports / 32 mixed of 163): log identity checks and screening rows, per redteam-C07 R3 base_rate_comment (missing)
- [X] T022 Apply verdict narrow: R3 revised_text becomes the red team's proposed wording (workspace-enforced at commit, grain sets refusals, persistent user-set locks unevaluated in music software); old text logged; argument_note rewritten from counted links, per redteam-C07 R3 verdict/proposed_wording (contradicts)
- [X] T023 Write C07-R3 `redteam_response` covering every R3 audit item, verdict and must_answer; validate C07.json parses, per brief (missing)

## Phase 10: Convergence

- [X] T024 Accept the round-4 decision on MOODS for C07-R3: keep directness "direct" (music domain) but record it as partial for R3; correct its finding (symbol types and actions per lectern, set by the archivist per instrument and role; some changes routed to an operator; musicians may edit other lecterns, p.232) and entailment; replace `redteam_rebuttal` with the decision; update the R3 note and the MOODS redteam_response items, per review-round4-C07 links[6] and redteam_response_audit.issues[0] (contradicts)
- [X] T025 Set the C07-R3 SeraEdit link `directness` back to "direct" (partial lives in the review verdict and directness_scope), per review-round4-C07 links[7] (contradicts)
- [X] T026 Read src/orchestration/context_compression.cpp, role_context.cpp and region_instructions.cpp and fix C07-R3 revised_text and responses: locks are stated to the model and enforced at commit "whether or not the model honours them"; lock units are section, track, bar region, note, chord (no song lock), per review-round4-C07 code_citation_audit.errors (contradicts)
- [X] T027 Replace the MOODS sentence in the C07-R3 argument_note with the reviewer's wording (MOODS as context; no counted music study tests locks), per review-round4-C07 argument_notes[2] (contradicts)
- [X] T028 Rewrite C07-R3 `no_direct_search` to cover the whole reason (no counted music link), per review-round4-C07 no_direct_search_review[1] (contradicts)
- [X] T029 Set review_status "reviewed (review-round4-C07)" on the reviewed R3 entries and add `answer_type` to every C07-R3 redteam_response item, per review-round4-C07 record_fixes[4] and the brief legend (missing)

## Phase 11: Convergence

- [X] T030 Re-read origin/main (ef73eb90) src/orchestration/state.cpp:333-369, src/mgl/transaction.cpp:93-103, src/workspace/service.cpp:508-524 and include/midigenesis/core/score.h:67-76, then narrow the Governance Decay (doi:10.48550/arxiv.2606.22528) contrary `bearing` in C07-R3 with the reviewer's section-grain wording, logging the previous wording, per review-round5-C07 W2 and code_citation_audit.errors[1] (contradicts)
- [X] T031 Add the section-grain caveat to C07-R3 `argument_note` ('(for a locked section only its record; its notes through MGL operations or a region lock)'), logging the previous wording, per review-round5-C07 W3 and argument_notes[2] (partial)
- [X] T032 Rewrite the C07-R3 `revised_text` parenthesis so it says the notes of a locked section are protected only by MGL region operations or a region lock and an envelope-level proposal that changes them is accepted, logging the previous wording, per review-round5-C07 W4 and code_citation_audit.errors[0] (contradicts)
- [X] T033 Add 'reviewed (review-round4-C07)' suffixes to the two C07-R3 link `change` fields (MOODS, SeraEdit) that still say 'needs independent re-review', per review-round5-C07 W9 (partial)
