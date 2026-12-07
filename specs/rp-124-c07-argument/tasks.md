# Tasks: Argument node C07 (RP-124)

**Input**: Design documents from `specs/rp-124-c07-argument/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/node.md, quickstart.md
**Tests**: none requested; validation by quickstart.md checks.
**Order**: runs after RP-062..RP-065 implement (Phase B, after the lead's "proceed").

## Phase 1: Setup

- [X] T001 Create `docs/lab/paper/argument-nodes/` if absent (the file `docs/lab/paper/argument-nodes/C07.md` is new; no other file in that folder is touched)

## Phase 2: Foundational

- [X] T002 Collect the node's sources: final C07-R1..R4 links and argument notes from `docs/lab/paper/evidence/literature/C07.json` (counted per `docs/lab/paper/claim-evidence-matrix.csv`, revision-3 merges noted as unreviewed), the C07 entry of `docs/lab/paper/counterarguments.md`, X4 from `docs/lab/paper/experiments.md`, pillar and dependency lines from `docs/lab/paper/argument-map.md`; ignore the stale `closest_work`/`gaps` text of `lit/C07.json`

## Phase 3: User Story 1 - Reader sees why C07 holds and how far (P1)

**Goal**: six-field node <= 275 words. **Independent test**: quickstart steps 1, 2 and 4.

- [X] T003 [US1] Write `## C07` and **Final wording** in `docs/lab/paper/argument-nodes/C07.md`: one sentence, preservation only (accepted state unchanged when proposals are stale or touch protected units), refusal cost kept; no durability, completion, merging or quality claim
- [X] T004 [US1] Write **Warrant**: R1 detects invalidated proposals at the checked granularity; R2 refused proposals leave no partial change (in memory; storage only if correctly implemented); R3 protects locked units; R4 follows from R1/R2; mechanism indirect (transactions, groupware), observed directly but narrowly (SeraEdit, IteraSong, MOODS)
- [X] T005 [US1] Write **Qualifiers**: one single-author study covers R1-R4 on constructed faults; no crash-time or persistent-lock study; per-role/per-patch protection; invalid proposals covered only by general abort behaviour; Gray, Haerder-Reuter and Pillai shared with C09
- [X] T006 [US1] Write **Counterargument**: `counterarguments.md` C07 (conservatism; protection-versus-completion; contention; merging); concede SeraEdit 34/110 and 73 vs 105 and contention cost; rebut scope (preservation, not completion or the only design); cite Bailis et al. with "(unreviewed)" only if RP-062 merged it
- [X] T007 [US1] Write **Experiments**: X4 only (stale 80/80, locked 80/80, invalid 80/80 refused with state unchanged, controls 80/80 accepted; 8/8 workspaces, Wilson 0.68-1.00) with limits: single process, no AI actor, no concurrency, no crash test, false refusals under locks untested, harness committed after the run

## Phase 4: User Story 2 - Edges fit the thesis (P2)

**Goal**: edges named by claim ID. **Independent test**: quickstart step 3.

- [X] T008 [US2] Write **Edges** in `docs/lab/paper/argument-nodes/C07.md`: C05 depends on C07 (tool proposals safe because edits are transactional); C06 relies on preserved accepted state; C09 shares Gray, Haerder-Reuter and Pillai (not independent; versioning complements refusal); C20 pillar P4 reproducible state; confirm or correct each against `argument-map.md`

## Phase 5: Polish

- [X] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-124-c07-argument/contracts/node.md` (<= 275 words, six fields in order, every cited work counted or marked unreviewed, quotes < 15 words); shorten fields, never drop them
- [X] T010 Confirm no other file changed (`argument-map.md`, `counterarguments.md`, `lit/C07.json`, manuscript untouched); record "node written, awaiting the lead's adversarial check"

## Dependencies

RP-062..RP-065 T-final → T001-T002 → US1 (T003-T007, same file, sequential) → US2 (T008) → T009-T010.

## Implementation strategy

MVP = US1 (the node's argument). US2 adds the edges for the lead's merge.

## Phase 6: Convergence

- [X] T011 Lead: adversarial check of `docs/lab/paper/argument-nodes/C07.md` before merging it into `argument-map.md`: (a) Agrawal et al. in the counterargument is a reviewed C07 contrary entry from `counterarguments.md` (allowed by FR-004; SC-002 names only links), (b) Bailis et al. is marked unreviewed pending RP-062 T012, (c) 275 words is at the FR-003 maximum above the ~250 target; node state until then: written, awaiting the lead's adversarial check (missing/partial; owned by the lead) — done: lit/review-round3-C07.json node_review (Agrawal et al. allowed as a contrary entry, Bailis marker stale and removed, 275 words within FR-003)

## Phase 7: Convergence

- [X] T012 In the Counterargument field of `docs/lab/paper/argument-nodes/C07.md`, replace the Bailis clause with the I-confluence analogy ("whole-state checks can refuse changes whose merge keeps every invariant (Bailis et al., by analogy)") and add the Agrawal balance (optimistic control did best at low, interactive load), per review-round3-C07.json node_review issues 1-2 and proposed_counterargument_field (partial)
- [X] T013 Scope the Warrant's music-editor sentence to "SeraEdit (R1-R4) and IteraSong (R4)" in `docs/lab/paper/argument-nodes/C07.md`, per review-round3-C07.json node_review issue 3 (contradicts)
- [X] T014 Add the X4 limit that stale cases are whole older scores, so any check refuses them (whole-score granularity), to the Experiments field of `docs/lab/paper/argument-nodes/C07.md`, per review-round3-C07.json node_review issue 4 (missing)
- [X] T015 Drop the Qualifiers sentence on C09 source sharing (Edges already states it) and keep the node <= 275 words with six fields, per review-round3-C07.json node_review issue 6 and FR-003 (partial)
- [X] T016 Record in `specs/rp-124-c07-argument/contracts/node.md` the reading that reviewed contrary entries from `counterarguments.md` (e.g. Agrawal et al.) may be cited in the Counterargument field under FR-004, which SC-002's link-only wording does not override, per review-round3-C07.json node_review issue 2 (partial)
- [X] T017 Lead: adversarial check and merge of the revised node into `argument-map.md` (missing; owned by the lead) — done: lit/review-round4-C07.json and review-round5-C07.json node_review, node applied in 72ebf06c; C07 listed in argument-map.md Claim nodes and Edges (02bf2980); ledger RP-124 done ac8ee31f

## Phase 8: Convergence

- [X] T018 Replace `revised_claim` in docs/lab/paper/evidence/literature/C07.json with the red team's proposed claim wording adapted to the reconciled reasons (base-revision check at whole-branch grain, all-or-nothing commit as a design property, commit-time locks, typed region-scoped edits; semantic staleness on merges, crash-time atomicity and persistent user-set locks not established; completion cost), logging the old text in `wording_log`, per redteam-C07 claim_verdict and proposed_claim_wording (contradicts)
- [X] T019 Update `counterargument`, `gaps` and `closest_work` in docs/lab/paper/evidence/literature/C07.json for the reconciled direct counts (R1 1, R2 1, R3 1, R4 2), the R4 replacement and the merged red-team works, and add a claim-level `redteam_response` answering strongest_counterargument and claim_verdict, per redteam-C07 strongest_counterargument (missing)
- [X] T020 Rewrite docs/lab/paper/argument-nodes/C07.md (six fields, at most 275 words): final wording; warrant from counted links including the write-skew limit (R1) and the new R4; qualifiers; counterargument field stating the red team's strongest counterargument and the honest answer (whole-branch check refuses same-branch cross-unit staleness but over-refuses disjoint work, unmeasured); X4 with whole-score caveat; edges incl. C01 (R4 moved from C01); pending items marked "(pending re-review)", per RP-124 acceptance and redteam-C07 (contradicts)
- [X] T021 Check the node word count and that every cited work is counted or a reviewed/merged contrary entry; record the count in specs/rp-124-c07-argument/tasks.md notes, per FR-003/FR-004 (missing)

Note (T021, 2026-12-03): node is 260 words (251 excluding field labels and heading), six fields; cited works are counted links or merged red-team contrary entries marked "(pending re-review)".

## Phase 9: Convergence

- [X] T022 In docs/lab/paper/evidence/literature/C07.json `revised_claim`, list MOODS as context only ("and, as context only, a 2002 cooperative score editor with role-based edit permissions (MOODS)") and keep the rest consistent with the round-4 R3 wording, per review-round4-C07 claim_wording.revised_claim_issue (contradicts)
- [X] T023 Rewrite `gaps` in docs/lab/paper/evidence/literature/C07.json with the round-4 direct counts (R1 1, R2 1, R3 0 with MOODS and SeraEdit partial, R4 2), drop "(pending re-review)", and give claim-level `redteam_response` items CL-01.. ids and `answer_type` codes, per review-round4-C07 claim_wording.gaps_fix and reconcile-brief answer-code legend (partial)
- [X] T024 Rewrite docs/lab/paper/argument-nodes/C07.md (<= 275 words): reviewer's final wording (locality credited to MGL region operations); R3 warrant by analogy (Gray et al. 1976; Ellis and Gibbs; no counted music link); delete both "(pending re-review)" markers; qualifiers stating SeraEdit (one author, one model alias, 20 synthetic scores) is the only direct link for R1 and R2 and one of two for R4, and R3 has no counted music link; edges: justify C06, drop C05, per review-round4-C07 node_review.issues (contradicts)
- [X] T025 Check the node word count and that every cited work is a counted link (revision >= 3 with source_url and cache_sha256) or a reviewed contrary entry; record the count as a note, per FR-003/FR-004 (missing)

Note (T025, 2026-12-03): node is 275 words by wc -w (limit 275), six fields, no pending markers. Warrant cites only C07 links (Kung-Robinson, Berenson, Gray, Haerder-Reuter, Bernstein Ch.6, Gray et al. 1976, Ellis-Gibbs, SeraEdit, arXiv 2609.34994); Counterargument cites reviewed contrary entries (Pinckard, Gomez Ferro-Yabandeh, de Jesus, Pillai, Rebello). C05 edge dropped; C06 edge justified.

## Phase 10: Code alignment (paper-code-mismatches item(s) 7, 2026-12-03)

**Goal**: paper text for C07 matches the code on origin/main (e0efad1c). **Independent test**: each stated code fact has a file:line on origin/main; no unchanged statement contradicts it.

- [X] T026 Verify the code facts of paper-code-mismatches item(s) 7 (docs/lab/round6/paper-code-mismatches.md) at origin/main and record file:line: src/orchestration/state.cpp:363-368 and include/midigenesis/core/score.h:67-76 (section lock compares the Section record, not notes)
- [X] T027 Correct `docs/lab/paper/evidence/literature/C07.json` to match the code, neutrally and without product promises: C07-R3 `revised_text` (lock grain), `gaps`; add a `wording_log` entry per change with the previous wording; do not change links, verdicts, access, source_url, cache_sha256, directness or review files
- [X] T028 Correct `docs/lab/paper/argument-nodes/C07.md`: Qualifiers: section locks check metadata at commit, MGL refuses note edits (<= 275 words, whole file); shorten fields, never drop them
- [X] T029 Run `python -I scripts/quality_gate.py scan` (T10: 0 wording hits) and check that `lit/C07.json` parses

## Phase 11: Convergence

- [X] T030 Rewrite the code-alignment sentence of `gaps` in docs/lab/paper/evidence/literature/C07.json so a locked section's notes are protected only by a region lock (state.cpp:369) or MGL replaceRegion (transaction.cpp:93-103) and an envelope-level proposal changing them passes the commit (read from code, not tested), logging the previous wording, per review-round5-C07 W5 and claim_wording.gaps_fix (contradicts)
- [X] T031 Fix the stray 'and' in the closing list of `revised_claim`, logging the previous wording, per review-round5-C07 W10 (partial)
- [X] T032 Edit docs/lab/paper/argument-nodes/C07.md: Qualifiers 'Section locks guard only section metadata at commit; envelope edits to their notes pass.'; Final wording '; only at the checked granularity'; Experiments 'state unchanged; stale cases are whole older scores; no AI actor' and 'locked-track'; Edges 'P4 with C08, C09, C20'; keep <= 275 words by wc -w on the whole file, per review-round5-C07 W6, W11 and node_review.issues (partial)
- [X] T033 Add claim-level `redteam_response` items CL-07.. answering every review-round5-C07 finding (W1-W11, redteam_response_audit issues, node edges for argument-map.md/C06.md left to the lead) with answer_type a/b/c/d, per reconcile-brief answer codes (missing)
- [X] T034 Add 'reviewed (...)' suffixes to the three displaced-reason `change` fields that still say 'needs independent re-review', per review-round5-C07 W9 (partial)
- [X] T035 Validate: C07.json parses and keeps indent=1 format; every reason link has non-empty source_url and access full_text; simulate counts (R1 4/1, R2 5/1, R3 3/0, R4 4/2); `python -I scripts/quality_gate.py scan` clean; record node word count as a note, per FR-003/FR-004 and the brief (missing)

Note (T035, 2026-12-03): node is 275 words by wc -w on the whole file (limit 275; same rule as rounds 3-5), six fields. Counts simulated with tools/integrate.py load_reviews()/countable() and the revision-3 provenance gate: R1 4/1, R2 5/1, R3 3/0, R4 4/2 (unchanged). Eight revision-2 links have no source_url (allowed by the revision < 3 rule; unchanged). quality_gate scan: 0 wording hits. Map edits left to the lead: argument-map.md 'P3 needs P4 ... (C05 -> C07)' and C06.md reciprocity of 'supports C06'.

## Phase 12: Warrant joining clause (RP-002 FR-002, checklist review 2026-12-03)

- [X] T036 Add the FR-002 joining clause to the Warrant of docs/lab/paper/argument-nodes/C07.md (RP-002 T046): "Jointly, R1-R3 make refusals change nothing; R4 confines edits." (revised_claim sentence 1; C07-R1..R4 revised_text). Trims: R1 "refuses proposals predating an intervening commit, missing write skew" (same content); Experiments "stale, locked-track, invalid edits ...; stale cases whole older scores; no AI actor, concurrency, crash, false-refusal test" (all four SC-003 scope limits kept). Six fields 271 -> 275 (RP-002 rule: six field lines, bold labels included; heading, bullet markers, Check excluded); Edges unchanged
- [X] T037 Update the node heading in spec.md, contracts/node.md and data-model.md from `## C07` to `### C07 (RP-124) - <title>` and the SC-001 counting note from whole-file `wc -w` to the RP-002 rule, with dated notes (RP-002 T049)

## Phase 13: Convergence

- [X] T038 Update quickstart.md step 1: it counts the whole file with `split()` (spec SC-001 now uses the RP-002 rule) and checks labels `**Final wording` and `**Counterargument`, which the node no longer uses (`**Claim (final)`, `**Strongest counterargument`), so it prints False for two fields; replace with the RP-002 six-field count and the six current labels per SC-001 (contradicts) — done: quickstart.md step 1 replaced with the RP-002 six-field count over the current labels (Claim (final), Warrant, Qualifiers, Strongest counterargument, Experiments, Edges) with a dated note; command run: prints `6 275`

## Phase 14: Joining-clause review (independent reviewer, 2026-12-03)

- [X] T039 Review the T036 joining clause and trims against lit/C07.json, FR-002 and review-round3..5-C07 — done: "R1-R3 make refusals change nothing" blurred which reason refuses and which keeps state; now "Jointly, refusals change nothing (R1-R3) and R4 confines region edits." (R1 stale and R3 locked refusals, R2 all-or-nothing; R4 region operations; within Claim (final)); trims keep every review-required limit (whole older scores; no AI actor, concurrency, crash, false-refusal test); to stay at 275: Qualifiers "Section locks guard only metadata at commit" (section implied by the subject). Six fields 275 by the RP-002 rule

## Phase 15: Convergence

- [x] T040 Add the Check line to the C07 node (it has none) in the recorded form "- **Check:** review-round5-C07 — revise, applied; closed (adversarial-review.md, Round 2 (node checks))" (lead decision 2026-12-03), outside the word count, per rp-002 FR-007 and the umbrella contract (missing) — open: C07 node edits belong to the agent holding C03-C08 (lead) — done: Check line added to C07 (2026-12-03), word count unchanged (275)
