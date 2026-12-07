# Tasks: Evidence C07-R4 (RP-065)

**Input**: Design documents from `specs/rp-065-c07-r4-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: runs after RP-064 (T008 done); last of the four C07 evidence features. Phase B starts only after the lead's
"proceed".

## Phase 1: Setup

- [X] T001 Snapshot `docs/lab/paper/evidence/literature/C07.json` to the scratchpad `sk-c07/C07.before-rp065.json`, confirm it parses, and re-derive the C07-R4 baseline (6 links; matrix: Kung-Robinson, Bernstein et al., SeraEdit, IteraSong counted; Haerder-Reuter, Berenson partial; 4 contrary entries)

## Phase 2: Foundational

- [X] T002 Extract the round-2 C07-R4 comment ("accept with note") and the claim-level SeraEdit contrary check from `docs/lab/paper/evidence/literature/review-round2-C07-C08-C09-C20.json` as the compliance test (derivative of R1/R2; 183-fingerprint measurement shared with R2; IteraSong pre-mutation; 34/110 and 73 vs 105 cost, -8.18 points [-21.10, 5.50] for balance)

## Phase 3: User Story 1 - Target met honestly (P1)

**Goal**: >= 3 counted, >= 1 direct, derivative status stated. **Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Check the 6 C07-R4 links in `docs/lab/paper/evidence/literature/C07.json` against `docs/lab/paper/claim-evidence-matrix.csv`; keep Haerder-Reuter and Berenson as partial links ("MUST stay recorded as partial and MUST NOT be cited in the argument note"); change no link field
- [X] T004 [US1] Compare C07-R4 `argument_note` sentence by sentence with the T002 test and the counted links; keep if compliant (<= 4 sentences, names derivative status, shared SeraEdit measurement, IteraSong pre-mutation checks, completion cost), otherwise minimally edit

## Phase 4: User Story 2 - Contrary list clean (P2)

**Goal**: no true duplicates; decision recorded. **Independent test**: quickstart step 1 (second line `True`).

- [X] T005 [US2] Apply the duplicate rule (an entry is a duplicate iff work_key, locator and finding coincide) to C07-R4 `contrary` in `docs/lab/paper/evidence/literature/C07.json`; expected: no duplicates (Gray TR p. 2 vs TR pp. 9-10 differ), so no entry is removed
- [X] T006 [US2] Append to C07-R4 `note` in `docs/lab/paper/evidence/literature/C07.json` one dated sentence: the two Gray 1981 contrary entries are distinct findings (side effects outside the store; waits are aborts) and both stay
- [X] T007 [US2] Append a file-check line to `docs/lab/paper/evidence/literature/search-log-C07.jsonl` (source "file", notes starting "C07-R4", outcome of T004-T005)

## Phase 5: Polish

- [X] T008 Run quickstart.md steps 1-3 and the contract checks in `specs/rp-065-c07-r4-evidence/contracts/reason-evidence.md`; confirm C07-R1..R3 are byte-identical to the T001 snapshot
- [X] T009 Record the outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

T001-T002 → US1 (T003-T004) → US2 (T005-T007) → T008-T009 → RP-124 (argument node) may start.
Parallel: none (single shared file); T002 reads a different file [P-eligible with T001].

## Implementation strategy

MVP = US1 (count and derivative status). US2 is record hygiene.

## Phase 6: Convergence

- [X] T010 Lead: independent re-review of the dated C07-R4 note sentence (two distinct Gray 1981 contrary entries kept) in `docs/lab/paper/evidence/literature/C07.json`, then rerun `docs/lab/paper/tools/integrate.py`; feature state until then: implemented, awaiting re-review per FR-007 (missing; owned by the lead) — done: lit/review-round3-C07.json (dated C07-R4 note sentence; the two Gray 1981 contrary entries are distinct findings)
- [X] T011 Lead: review the claim-level edits made under the lead's Phase B instruction (rewritten `gaps` with round-2 direct counts R1 1, R2 1, R3 2, R4 2; `closest_work` SeraEdit entry now full text from the author R1 manuscript; new `wording_log` line) in `docs/lab/paper/evidence/literature/C07.json`; outside this feature's spec scope per FR-006 (unrequested; owned by the lead) — done: lit/review-round3-C07.json claim_level_review (gaps counts R1 1, R2 1, R3 2, R4 2, closest_work, wording_log)

## Phase 7: Convergence

- [X] T012 Correct the SeraEdit `closest_work` entry in `docs/lab/paper/evidence/literature/C07.json`: Zenodo deposit rights are MIT (DataCite), CC BY 4.0 is the SoftwareX version of record, which is gold OA and returned 403 to automated retrieval (not "not reachable lawfully"), per review-round3-C07.json claim_level_review.closest_work (contradicts)
- [X] T013 Rewrite the garbled first sentence of claim-level `gaps` and add that stale refusal is whole-score granularity in SeraEdit and X4, so refusals of stale but disjoint, mergeable proposals (Bailis et al., by analogy) are unmeasured, per review-round3-C07.json claim_level_review.gaps (partial)
- [X] T014 Add to the C07-R4 Agrawal et al. 1987 contrary `bearing` the balance point that optimistic control did best at low, interactive load (Sec 7), with a `lead_fix` marker, per review-round3-C07.json contrary_reviews[1] (partial)
- [X] T015 Append a `wording_log` line recording the round-3 fixes, including that the earlier closest_work edit misattributed CC BY 4.0 to the Zenodo deposit, per review-round3-C07.json claim_level_review.wording_log (missing)
- [X] T016 Lead: re-check the round-3 claim-level and C07-R4 fixes, then rerun `docs/lab/paper/tools/integrate.py` (missing; owned by the lead) — done: lit/review-round4-C07.json and review-round5-C07.json (closure), fixes 72ebf06c; ledger RP-065 done ac8ee31f

## Phase 7: Convergence

- [X] T017 Concede red team RP-144 R4 verdict (concede/merge into R2): move the former C07-R4 (text, revised_text, links, contrary, note, argument_note) to a `displaced_reasons` entry of docs/lab/paper/evidence/literature/C07.json with status "merged into C07-R2 as a corollary" and its `redteam_response`, per redteam-C07 R4 verdict and must_answer (contradicts)
- [X] T018 Answer R4 cherry_picking (IteraSong 40/40 are pre-mutation input checks) and overstated_links (SeraEdit 183 fingerprints reused from R2) in the displaced entry's `redteam_response`, per redteam-C07 R4 cherry_picking and overstated_links (missing)
- [X] T019 Answer R4 missed_contrary (Hapuarachchi 2026, Madan and Tiwari 2026, Gomez Ferro and Yabandeh 2012) by pointing to their verified merges under C07-R2 and C07-R1, and the base-rate and directness comments, per redteam-C07 R4 audit (missing)
- [X] T020 Replace the R4 slot with a reason that passes the "why?" and "because" tests: the edit-locality candidate from lit/C01.json displaced_reasons (C01-R4 proposed_wording), adapted to C07 (typed region-scoped edits and a declared-scope check keep non-target accepted material unchanged; locality is not fit), with `because_test`, per lead rule (keep 4 reasons) (missing)
- [X] T021 Verify and add new C07-R4 links: SeraEdit leakage table (17/105, 18/92, 0/73; R1 manuscript Sec 3.1, cache sha256 a06d02d8...), arXiv 2609.34994 (DataCite identity, sha256 320272f3..., Sec 4.1/Table 1: 8,886 of 9,043 non-target bars kept after fine-tuning, base admission 29.37%), Composer's Assistant (DataCite 10.5281/zenodo.10265291, sha256 aaeef272..., REAPER region infilling) and DeepBach (arXiv 1612.01010, sha256 be2bf8c5..., MuseScore plugin), each merged_from "C01 displaced_reasons / redteam-RP-144", revision 3, awaiting re-review, with C07 directness (tested in music/score editing systems) (missing)
- [X] T022 Verify and add new C07-R4 contrary: Tan et al. 2022 (DataCite, sha256 4442f25c..., Table 3: structureness 2.75-3.12 for context-limited infilling vs 3.40, real 3.62) and SeraEdit's completion cost (34/110 erroneous refusals); state that the MidiGenesis workspace commit checks no declared scope for unlocked material (an edit replaces the whole score, X4 deviation 7), so locality holds for typed MGL operations (src/mgl/transaction.cpp replaceRegion) and for locked units only (missing)
- [X] T023 Write the new C07-R4 argument_note (at most 4 sentences, counted links only), note, no_direct_search-free status, and log/screen the identity checks in search-log-C07.jsonl and screening-C07.csv; validate C07.json (missing)

## Phase 8: Convergence

- [X] T024 Add `source_url` (https://arxiv.org/pdf/1612.01010, download sha256 checked against the cache) and `cache_file` docs/pdf/arxiv-1612.01010.pdf to the C07-R4 DeepBach link, per review-round4-C07 links[11] PROVENANCE GATE (missing)
- [X] T025 Remove the base model's 29% checker admission from the C07-R4 argument_note and the arXiv 2609.34994 entailment (admission is format and reachability, not leakage); fix U+FFFD in the authors field (Helio Cortes Vieira Lopes, accented as on the PDF title page); rewrite counterevidence/bearing and drop verdict_proposed and other contrary-only fields on that supporting link, per review-round4-C07 links[9] (contradicts)
- [X] T026 Note in C07-R4 that its evidence and contrary set come from the C01 searches and red team RP-138 (no C07-specific search), state that SeraEdit's 0/73 was enforced partly by refusing leaking patches, and say in the because_test that the workspace-contract part overlaps R3 (locality holds for MGL region operations), per review-round4-C07 no_direct_search_review[2], argument_notes[3] and redteam_response_audit.issues[4] (missing)
- [X] T027 Mark the displaced former R4's link `change` strings "displaced, not counted"; set review_status "reviewed (review-round4-C07)" on reviewed R4 entries; add `answer_type` to all redteam_response items of the new R4 and of the displaced entry, per review-round4-C07 r4_replacement_audit.displaced_old_r4, record_fixes[4] and the brief legend (missing)

## Phase 9: Convergence

- [X] T028 Change the arXiv 2609.34994 `entailment` in C07-R4 from 'base-model preservation is not reported' to 'not reported separately' with the base model's conditional compliance for the two inpainting states (.79, .69; Table 1 p.9, re-read), logging the previous wording, per review-round5-C07 W7 and links[5] notes (partial)
- [X] T029 Reword the SeraEdit C07-R4 `finding` and the C07-R4 `argument_note` so the 0/73 is stated as among produced scores with whole-patch rollback by design (Sec 2.3 'rejects and rolls back the whole patch'; Sec 3.1 table 105 vs 73 produced; refusals not broken down by cause), not as observed refusal of leaking patches, logging the previous wording, per review-round5-C07 W8 and argument_notes[3] (contradicts)
- [X] T030 Add a 'reviewed (review-round4-C07)' suffix to the Composer's Assistant 2 contrary `change` field that still says 'needs lead re-review', per review-round5-C07 W9 (partial)
