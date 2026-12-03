# Tasks: Evidence C09-R2 (RP-071)

**Input**: Design documents from `specs/rp-071-c09-r2-evidence/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: none beyond the quickstart checks (research feature).

**Gate**: Phase B only, after the lead's "proceed" and after RP-070 has finished writing `docs/lab/paper/lit/C09.json`
(serial writer order RP-070 → RP-073).

Paths relative to `C:/GIT/MidiGenesis`; env `SPECIFY_FEATURE_DIRECTORY=specs/rp-071-c09-r2-evidence`, `SPECIFY_FEATURE_NO_PERSIST=1`;
Python `-I`; scratch `sk-c09/` under the session scratchpad.

## Phase 1: Setup

- [X] T001 Record the current C09-R2 `links` work keys, `contrary` work keys and `argument_note` from `docs/lab/paper/lit/C09.json` into `sk-c09/rp-071-before.json`

## Phase 2: Foundational

- [X] T002 Derive counted and direct C09-R2 links from `docs/lab/paper/claim-evidence-matrix.csv` and `lit/review-round2-C07-C08-C09-C20.json` (review directness wins) into `sk-c09/rp-071-counts.json`; expected 5 counted (Gray, Decibel, MOODS, SHARP, IteraSong)

## Phase 3: User Story 1 - Absence of candidates confirmed (P1)

**Goal**: recorded negative sweep. **Independent test**: quickstart step 1.

- [X] T003 [P] [US1] List all files in the eight `docs/lab/paper/lit/candidates/scout-*/` directories and record per directory the files and the count of items with `target_reason`/`claim_reason` C09-R2 or file name `C09-R2*` in `sk-c09/rp-071-sweep.json`
- [X] T004 [US1] If any C09-R2 item is found, stop and report it to the lead (do not merge under this feature); otherwise note "0 candidates" for the converge section

## Phase 4: User Story 2 - Argument note matches the round-2 review (P1)

**Goal**: note meets contract items 2-5. **Independent test**: quickstart step 2.

- [X] T005 [US2] Split the live C09-R2 `argument_note` in `docs/lab/paper/lit/C09.json` into sentences and check (a) <= 4 sentences, (b) supporting works only from Gray, Decibel, MOODS, SHARP, IteraSong, (c) SHARP did not keep version trees between sessions, (d) IteraSong restart behaviour unknown, (e) concession (Pillai routed to C09-R1; no measured fidelity); record pass/fail per point in `sk-c09/rp-071-notecheck.json`
- [X] T006 [US2] If any point fails, make the minimal edit to C09-R2 `argument_note` in `docs/lab/paper/lit/C09.json` (<= 4 sentences, counted links only) and append a search-log line with notes `RP-071 note-edit` to `docs/lab/paper/lit/search-log-C09.jsonl`; if all pass, make no edit

## Phase 5: User Story 3 - Directness recorded (P2)

**Independent test**: >= 1 direct counted link.

- [X] T007 [US3] Confirm from `sk-c09/rp-071-counts.json` that at least 1 counted C09-R2 link has review directness "direct"; no `no_direct_search` is added to `docs/lab/paper/lit/C09.json`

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
