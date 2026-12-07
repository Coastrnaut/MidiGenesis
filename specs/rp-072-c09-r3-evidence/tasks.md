# Tasks: Evidence C09-R3 (RP-072)

**Input**: Design documents from `specs/rp-072-c09-r3-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-071 has finished writing `docs/lab/paper/evidence/literature/C09.json`
(serial writer order RP-070 → RP-073).

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-072-c09-r3-evidence`, `SPECIFY_FEATURE_NO_PERSIST=1`;
Python `-I`; scratch `sk-c09/` under the session scratchpad.

## Phase 1: Setup

- [X] T001 Record the current C09-R3 `links` work keys, `contrary` work keys and `argument_note` from `docs/lab/paper/evidence/literature/C09.json` into `sk-c09/rp-072-before.json`

## Phase 2: Foundational

- [X] T002 Derive counted and direct C09-R3 links from `docs/lab/paper/claim-evidence-matrix.csv` and `lit/review-round2-C07-C08-C09-C20.json` (review directness wins) into `sk-c09/rp-072-counts.json`; expected 4 counted (Decibel, OrpheusDB, MOODS, SHARP), 2 direct

## Phase 3: User Story 1 - Absence of candidates confirmed (P1)

**Goal**: recorded negative sweep. **Independent test**: quickstart step 1.

- [X] T003 [P] [US1] List all files in the eight `docs/lab/paper/evidence/literature/candidates/scout-*/` directories and record per directory the files and the count of items with `target_reason`/`claim_reason` C09-R3 or file name `C09-R3*` in `sk-c09/rp-072-sweep.json`
- [X] T004 [US1] If any C09-R3 item is found, stop and report it to the lead (do not merge under this feature); otherwise note "0 candidates" for the converge section

## Phase 4: User Story 2 - Argument note matches the round-2 review (P1)

**Goal**: note meets contract items 2-5. **Independent test**: quickstart step 2.

- [X] T005 [US2] Split the live C09-R3 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` into sentences and check (a) <= 4 sentences, (b) supporting works only from Decibel, OrpheusDB, MOODS, SHARP, (c) MOODS supports R2 and R3 from one Sec 5 design, (d) local-first merge-difficulty concession, (e) per-pattern / per-operator isolation scope; record pass/fail per point in `sk-c09/rp-072-notecheck.json`
- [X] T006 [US2] If any point fails, make the minimal edit to C09-R3 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` (<= 4 sentences, counted links only) and append a search-log line with notes `RP-072 note-edit` to `docs/lab/paper/evidence/literature/search-log-C09.jsonl`; if all pass, make no edit

- [X] T007 [US2] Decide on the SHARP dual-use remark per research D3: add it to the C09-R3 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` only if the note stays <= 4 sentences with points (c)-(e) of T005 (MOODS non-independence, local-first concession, per-pattern / per-operator scope) intact; otherwise record it for the lead in the converge section of `specs/rp-072-c09-r3-evidence/tasks.md`
## Phase 5: User Story 3 - Directness recorded (P2)

**Independent test**: >= 1 direct counted link.

- [X] T008 [US3] Confirm from `sk-c09/rp-072-counts.json` that at least 1 counted C09-R3 link has review directness "direct"; no `no_direct_search` is added to `docs/lab/paper/evidence/literature/C09.json`

## Phase 6: Polish

- [X] T009 Run the quickstart checks in `specs/rp-072-c09-r3-evidence/quickstart.md` and compare C09-R3 `links` against `sk-c09/rp-072-before.json` (no link removed)
- [X] T010 Record in the converge section of `specs/rp-072-c09-r3-evidence/tasks.md`: sweep result, note result, status ("implemented, no change" or "implemented, awaiting re-review"), the SHARP decision, and the stale ledger baseline flag for the lead

## Dependencies

Setup → Foundational → US1 and US2 (independent; US2 edits `C09.json` only if needed) → US3 → Polish.

## Parallel example

T003 (sweep) can run alongside T005 (note check): different files, both read-only.

## Implementation strategy

MVP = US1 + US2 check without edits. Edit only on a failed point; stop and report on any unexpected candidate.

## Phase 7: Convergence

Status: implemented, awaiting re-review (2026-12-03). Sweep: 8 of 8 `lit/candidates/scout-*` directories checked; 0
items target C09-R3. Note check: all T005 points passed (4 sentences; counted links only; MOODS non-independence;
local-first concession; per-pattern / per-operator scope). SHARP decision (T007): the dual-use disclosure fitted, so
sentence 3 now adds that SHARP also supports both R2 and R3, from different sections (Sec 4.3.1, 4.4.2, 6.2.3-6.2.4
for R3; Sec 4.1-4.3, 6.2.1-6.2.2 for R2); the note stays at 4 sentences; one search-log line tagged
`RP-072 note-edit`. Links unchanged: 4 counted, 2 direct (MOODS, SHARP). Lead flag: the ledger baseline for RP-072
(2 verified / 0 direct) is stale; reported, not edited.

- [X] T011 Independent re-review (lead) of the edited C09-R3 `argument_note` (SHARP dual-use sentence) in `docs/lab/paper/evidence/literature/C09.json` per FR-007 (partial)

## Phase 8: Convergence

Source: round-3 independent re-review `docs/lab/paper/evidence/literature/review-round3-C09.json` (C09-R3 4 counted / 2 direct; the
added SHARP wording is inaccurate). The re-review completes T011.

- [X] T012 Replace the SHARP clause of the C09-R3 `argument_note` in `docs/lab/paper/evidence/literature/C09.json` with the reviewer's wording: same version-tree design (Sec 4.3), different observed uses (backtracking Sec 6.2.1-6.2.2 for R2; comparing variants Sec 6.2.3-6.2.4 for R3), so the two links are not independent; at most 4 sentences per FR-003 (contradicts)

## Phase 9: Convergence

Source: red team RP-146 `docs/lab/paper/evidence/literature/redteam-C09.json` reason C09-R3 (verdict narrow). Answers are recorded in a
`redteam_response` list on C09-R3 in `docs/lab/paper/evidence/literature/C09.json`.

- [X] T013 Verify (Crossref, sha256 of the docs/pdf copy, locator read) and merge Shen et al. TOSEM 2023 (13.6% of 117,218 merge scenarios conflicted; build and test conflicts harder) into C09-R3 `contrary` with `merged_from: "redteam-RP-146"`, `revision: 3`, `review_status: "awaiting re-review"` per RP-146 audit.missed_contrary[0] (missing)
- [X] T014 Verify and merge Xu et al. 2026 (agent PR textual conflicts 19.8% intra-agent, 41.7% cross-agent) into C09-R3 `contrary` per RP-146 audit.missed_contrary[1] (missing)
- [X] T015 Screen the Variolite (Kery CHI 2017) and Sterman (CSCW 2022) leads, full text not read: log decisions and record in `redteam_response` per RP-146 audit.missed_contrary[2] (missing)
- [X] T016 Narrow C09-R3 `revised_text` to isolation and whole-alternative promotion, not merging, with the measured recombination cost; status `narrowed`; `wording_log` entry citing RP-146; rewrite `argument_note` (at most 4 sentences) per RP-146 verdict, proposed_wording, cherry_picking and FR-003 (contradicts)
- [X] T017 Scope SHARP and MOODS as per-pattern / per-command-list variants (`directness_scope`), and state that R3 has at most two independent music sources shared with R2, per RP-146 overstated_links and directness_disputes (partial)
- [X] T018 Answer must_answer: how MidiGenesis promotes or merges a draft branch, stale-revision handling and which engineering tests exist (MG-385, MG-388, MG-565), with no measured conflict rate, per RP-146 must_answer (partial)
- [X] T019 Record answers to the base_rate_comment and the claim-level strongest_counterargument in `redteam_response` per RP-146 (partial)
- [X] T020 Append screening rows and one search-log line (tag RP-072 redteam) per FR-004 (missing)

## Phase 10: Convergence

Source: independent round-4 re-review `docs/lab/paper/evidence/literature/review-round4-C09.json` (C09-R3 contrary_reviews[Xu 2026],
argument_notes[C09-R3], redteam_response_audit.issues[1]).

- [X] T021 Add to the Xu et al. 2026 `limitations`: one co-active pair sampled per repository (747 pairs; 716 evaluable); cross-agent pairs are only 0.5% of co-active pairs, so the 41.7% rate describes a rare configuration (read in the cached PDF) per review-round4 contrary_reviews[Xu 2026] (partial)
- [X] T022 Add the optional precision to the C09-R3 `argument_note` (Xu's 41.7% concerns cross-agent pairs, 0.5% of co-active pairs) without exceeding four sentences per review-round4 argument_notes[C09-R3] (partial)
- [X] T023 Rewrite the Sterman et al. CSCW 2022 and Variolite (CHI 2017) screening rows and `redteam_response[2]`: open access (Sterman hybrid OA under CC-BY; Variolite bronze OA per OpenAlex) but the ACM DL blocked automated download (HTTP 403 on 2026-12-03), so not read; a person can read them; not "inaccessible" per review-round4 redteam_response_audit.issues[1] (contradicts)
- [X] T024 Append one search-log line (tag RP-072 review-round4) for the OpenAlex OA check and the blocked download per FR-004 (missing)

## Phase 11: Convergence

Source: independent round-5 re-review `docs/lab/paper/evidence/literature/review-round5-C09.json` after the round-4 fixes (commit 51f0ead5).

- [X] T025 Read Sterman et al. CSCW 2022 in full if an open-access copy is reachable without bypassing a bot check; if read, merge it as a verified contrary entry (`merged_from` redteam-RP-146, revision 3, awaiting re-review), rewrite `redteam_response[2]`, update the screening row and append a search-log line (tag RP-072 review-round5), and record whether it changes any answer per review-round5 redteam_response_audit.badly_answered_or_stale[3] and closure_verdict.standing_limits (partial)
- [X] T026 Replace the stale `redteam_response[0].action` and point `redteam_response[9]` to the C09 counterargument field and argument-nodes/C09.md per review-round5 redteam_response_audit.badly_answered_or_stale[0,2] (contradicts)
- [X] T027 Add `answer_type` to all 11 C09-R3 `redteam_response` items (0 b, 1 c, 2 c, 3 b, 4 b, 5 b, 6 b, 7 b, 8 c, 9 c; log item c) per review-round5 redteam_response_audit.proposed_answer_types (missing)
