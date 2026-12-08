# Tasks: Evidence C09-R2 (RP-071)

**Input**: Design documents from `specs/rp-071-c09-r2-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-070 has finished writing `docs/lab/paper/evidence/literature/C09.json`
(serial writer order RP-070 → RP-073).

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-071-c09-r2-evidence`, `SPECIFY_FEATURE_NO_PERSIST=1`;
Python `-I`; scratch `sk-c09/` under the session scratchpad.

## Phase 1: Setup

- [X] T001 Record the current C09-R2 `links` work keys, `contrary` work keys and `argument_note` from `docs/lab/paper/evidence/literature/C09.json` into `sk-c09/rp-071-before.json`

## Phase 2: Foundational

- [X] T002 Derive counted and direct C09-R2 links from `docs/lab/paper/claim-evidence-matrix.csv` and `lit/review-round2-C07-C08-C09-C20.json` (review directness wins) into `sk-c09/rp-071-counts.json`; expected 5 counted (Gray, Decibel, MOODS, SHARP, IteraSong)

## Phase 3: User Story 1 - Absence of candidates confirmed (P1)

**Goal**: recorded negative sweep. **Independent test**: quickstart step 1.

- [X] T003 [P] [US1] List all files in the eight `docs/lab/paper/evidence/literature/candidates/scout-*/` directories and record per directory the files and the count of items with `target_reason`/`claim_reason` C09-R2 or file name `C09-R2*` in `sk-c09/rp-071-sweep.json`
- [X] T004 [US1] If any C09-R2 item is found, stop and report it to the lead (do not merge under this feature); otherwise note "0 candidates" for the converge section

## Phase 4: User Story 2 - Argument note matches the round-2 review (P1)

**Goal**: note meets contract items 2-5. **Independent test**: quickstart step 2.

- [X] T005 [US2] Split the live C09-R2 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` into sentences and check (a) <= 4 sentences, (b) supporting works only from Gray, Decibel, MOODS, SHARP, IteraSong, (c) SHARP did not keep version trees between sessions, (d) IteraSong restart behaviour unknown, (e) concession (Pillai routed to C09-R1; no measured fidelity); record pass/fail per point in `sk-c09/rp-071-notecheck.json`
- [X] T006 [US2] If any point fails, make the minimal edit to C09-R2 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` (<= 4 sentences, counted links only) and append a search-log line with notes `RP-071 note-edit` to `docs/lab/paper/evidence/literature/search-log-C09.jsonl`; if all pass, make no edit

## Phase 5: User Story 3 - Directness recorded (P2)

**Independent test**: >= 1 direct counted link.

- [X] T007 [US3] Confirm from `sk-c09/rp-071-counts.json` that at least 1 counted C09-R2 link has review directness "direct"; no `no_direct_search` is added to `docs/lab/paper/evidence/literature/C09.json`

## Phase 6: Polish

- [X] T008 Run the quickstart checks in `specs/rp-071-c09-r2-evidence/quickstart.md` and compare C09-R2 `links` against `sk-c09/rp-071-before.json` (no link removed)
- [X] T009 Record in the converge section of `specs/rp-071-c09-r2-evidence/tasks.md`: sweep result, note result, status ("implemented, no change" or "implemented, awaiting re-review"), and the stale ledger baseline flag for the lead

## Dependencies

Setup → Foundational → US1 and US2 (independent; US2 edits `C09.json` only if needed) → US3 → Polish.

## Parallel example

T003 (sweep) can run alongside T005 (note check): different files, both read-only.

## Implementation strategy

MVP = US1 + US2 check without edits. Edit only on a failed point; stop and report on any unexpected candidate.

## Phase 7: Convergence

Status: implemented, no change (2026-12-03). Sweep: 8 of 8 `lit/candidates/scout-*` directories checked (scout-contra,
-eval, -hci, -llm, -music, -repro, -sys, -theory); 0 items target C09-R2 (the only C09 files are
`scout-repro/C09-R1.json`, `scout-repro/C09-R4.json` and `scout-contra/C09.json`, whose one item targets C09-R1). Note:
all reviewer points present (4 sentences; SHARP did not keep version trees between sessions; IteraSong restart
behaviour unknown; Pillai conceded and routed to C09-R1; supporting statements cite counted links only), so
`lit/C09.json` C09-R2 was not edited and no search-log line was added. Counts: 5 counted, 3 direct (MOODS, SHARP,
IteraSong); Simmhan et al. stays in `links` as partial, not counted. Lead flag: the ledger baseline for RP-071
(2 verified / 0 direct) is stale; reported, not edited (lead-owned).

No remaining work for this feature; no convergence tasks appended.

## Phase 8: Convergence

Source: red team RP-146 `docs/lab/paper/evidence/literature/redteam-C09.json` reason C09-R2 (verdict narrow). Answers are recorded in a
`redteam_response` list on C09-R2 in `docs/lab/paper/evidence/literature/C09.json`. Red-team merges are identity checks of works the red
team already found, not new searches (FR-008); no link is removed (FR-008).

- [X] T010 Verify (Crossref, sha256 of the docs/pdf copy, locator read) and merge Maes-Bermejo et al. EMSE 2022 (past snapshots buildable: 38%; under 10% of commits for half of 80 projects) into C09-R2 `contrary` with `merged_from: "redteam-RP-146"`, `revision: 3`, `review_status: "awaiting re-review"` per RP-146 audit.missed_contrary[0] (missing)
- [X] T011 Verify and merge Maes-Bermejo et al. EMSE 2024 (all tests pass in 52.53% of buildable snapshots; mixed) into C09-R2 `contrary` per RP-146 audit.missed_contrary[1] (missing)
- [X] T012 Verify and merge Samuel and Mietchen GigaScience 2024 (879 of 15,817 notebooks identical) into C09-R2 `contrary` per RP-146 audit.missed_contrary[2] (missing)
- [X] T013 Verify and merge Wu et al. 2026 (Git records AI involvement poorly; trailer on 1 of 39 commits) into C09-R2 `contrary` per RP-146 audit.missed_contrary[3] (missing)
- [X] T014 Mark Simmhan et al. as listing intended uses of provenance only, not counted, in its `limitations`/`verdict` per RP-146 audit.cherry_picking[1] (partial)
- [X] T015 Scope SHARP and IteraSong as direct only for in-session undo/backtracking, not persisted reconstruction (`directness_scope`), and MOODS as the only persisted-reconstruction music link, shared with R3, per RP-146 audit.overstated_links and directness_disputes (contradicts)
- [X] T016 Narrow C09-R2 `revised_text` to exact restoration of stored score data, excluding regeneration of the computation (C20) and causal provenance, status `narrowed`, `wording_log` entry citing RP-146, and rewrite `argument_note` (at most 4 sentences) per RP-146 verdict, proposed_wording and FR-003 (contradicts)
- [X] T017 Answer must_answer: restoring stored data vs regenerating (C20), the MidiGenesis revision round-trip tests that exist (MG-377, MG-390) and what the history records and omits (model id, request/response fingerprints, brief; transcripts opt-in; app version per workspace) per RP-146 must_answer (partial)
- [X] T018 Record answers to cherry_picking[0], base_rate_comment and the claim-level strongest_counterargument in `redteam_response` per RP-146 (partial)
- [X] T019 Append screening rows and one search-log line (tag RP-071 redteam) for the identity checks per FR-004 (missing)

## Phase 9: Convergence

Source: independent round-4 re-review `docs/lab/paper/evidence/literature/review-round4-C09.json` (C09-R2 contrary_reviews,
argument_notes, redteam_response_audit, claim_wording). Figures re-read in the cached PDFs before writing.

- [X] T020 Correct the Maes-Bermejo et al. 2022 contrary entry: "under 10% of commits in half the projects" is the 79-repository Apache replication (Sec 7.2; replication median 8.74%, Table 3; about 15% of the replication's commits built, Table 5), not the 80-project reproduction (mean per-project compilability 41%, Sec 7.3); use the reviewer's finding text and fix locator and limitations per review-round4 contrary_reviews[Maes-Bermejo 2022] (contradicts)
- [X] T021 Propagate the fix to C09-R2 `revised_text` ("half of 79 re-built Java projects"), `argument_note` and `redteam_response[0]`, with a `wording_log` entry citing review round 4 per review-round4 claim_wording.r2_revised_text_fix, argument_notes[C09-R2] and redteam_response_audit.issues[2] (contradicts)
- [X] T022 Set the Maes-Bermejo et al. 2024 venue to "Empirical Software Engineering 29:127" per review-round4 contrary_reviews[Maes-Bermejo 2024] (partial)
- [X] T023 Wu et al. 2026: limitations "preprint; NeurIPS 2026 workshop paper" (read in the PDF), and replace the argument_note sentence with the two-repository wording (AI-attribution channels disagreed; trailer on 1 of 39 commits revising the agent-notes file in one repository) per review-round4 contrary_reviews[Wu 2026] and argument_notes[C09-R2] (contradicts)
- [X] T024 Keep the R2 Pillai contrary entry for disclosure and make its counted-once note explicit (listed for disclosure, counted once under C09-R1) per review-round4 contrary_reviews[Pillai] (partial)
- [X] T025 Append one search-log line and screening rows (tag RP-071 review-round4) for the re-read figures per FR-004 (missing)

## Phase 10: Convergence

Source: independent round-5 re-review `docs/lab/paper/evidence/literature/review-round5-C09.json` after the round-4 fixes (commit 51f0ead5).

- [X] T026 Correct the Maes-Bermejo 2022 denominator in `finding`, `locator`, `limitations` and `verification.locator`: 14.40% of the replication's commits with a build configuration (Table 4; 14,664 of 101,811), not "about 15% of all commits"; 15.10% in Table 5 includes Ant configurations; re-read Tables 3-5 in the cached PDF first per review-round5 contrary_reviews[Maes-Bermejo 2022] (contradicts)
- [X] T027 Apply the same correction to `redteam_response[0]` and `[12]` responses per review-round5 wording_proposals[8,9] (contradicts)
- [X] T028 Replace the stale `redteam_response[0].action` "awaiting re-review" and point `redteam_response[11]` to the C09 counterargument field and argument-nodes/C09.md per review-round5 redteam_response_audit.badly_answered_or_stale[0,2] (contradicts)
- [X] T029 Optional precision in the C09-R2 `argument_note`: Maes-Bermejo 2024 all tests passed in a mean 52.53% of test-buildable snapshots (22.12% of all) per review-round5 argument_notes[C09-R2] (partial)
- [X] T030 Add `answer_type` to all 13 C09-R2 `redteam_response` items (0 b, 1 c, 2 c, 3 b, 4 c, 5 d, 6 b, 7 b, 8 c, 9 b, 10 b, 11 c; log item c), update the screening row and append a search-log line (tag RP-071 review-round5) per review-round5 redteam_response_audit.proposed_answer_types and FR-004 (missing)
