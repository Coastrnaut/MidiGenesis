# Tasks: Local Qwen and formats (RP-219)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-219-local-qwen-formats/`
**Tests**: none requested; quickstart greps are the checks.
**Rules for every task**: outcome blind (no run folder, MidiGenesis-out content, cells file, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; loopback only; 0 USD; no build, token, install, download
or commit; no edit to frozen or registered files.
P = `docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md`.

## Phase 1: Setup

- [X] T001 Create P with header (date EST, feature id, steer 844e3741f §8 item 10, origin rows N4 and 60 + 62, status "protocol, not run", outcome-blind statement, blockers, out-of-scope list of FR-011) in `docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md`

## Phase 2: Foundational

- [X] T002 Write the rules section in P: loopback only and no remote fallback (FR-003), fixed settings (D7), outcome labels (`admitted`, `rejected (stage)`, `refused`, `truncated`, `timeout`, `no_output`, `not_run (reason)`), log fields (FR-004/005), storage rule (FR-012), version rule (FR-002), claims allowed (FR-007)

## Phase 3: User Story 1 - Protocol fixed before any run (P1)

**Independent test**: quickstart steps 1-3 and 5.

- [X] T003 [US1] Write the format table (MGL, ABC, JSON: prompt instruction, admission rule, released converter or "none known: not_run unless shipped") in P
- [X] T004 [US1] Write the cell table Q1-Q4 (format, envelope, calls = 12 prompts x seeds 11, 12) in P
- [X] T005 [US1] Write the prompt table with 12 id slots, the fallback rule (12 new briefs committed with P) and the exclusions in P
- [X] T006 [US1] Write the analysis section: per-cell admitted/24 with 95% Wilson interval; C-FMT (Q1 vs Q3, Q1 vs Q4) and C-ENV (Q1 vs Q2) as paired counts per prompt and seed; T1 side-table rule; "descriptive only" in P
- [X] T007 [US1] Write the empty Report (protocol-sha slot, binary sha256, model id, four log-path and hash slots, per-cell table with 0 rows, "USD: {n}", "non-loopback calls: {n}", wording-check line) in P
- [X] T008 [US1] Write asks (DEV prompt ids, released local-provider command, converters, structured-output support, operator) in `specs/rp-219-local-qwen-formats/handoff.md`
- [ ] T009 [US1] Record P's commit sha in the Report once the research lead commits P (blocked: research lead commit; prompt ids must be filled first)
- [ ] T010 [US1] Fill the 12 prompt ids from the lead's DEV list, or write 12 new briefs, before the commit (blocked: lead's DEV prompt list)

## Phase 4: User Story 2 - Run locally on released binaries (P2)

- [ ] T011 [US2] Run Q1-Q4 (96 calls) and keep one log per cell under `out/` (blocked: T6, released binaries, local model running, T009)
- [ ] T012 [US2] Fill the Report from the four logs: per-cell counts, intervals, paired contrasts, log hashes, USD 0, non-loopback 0 (blocked: T011)
- [ ] T013 [US2] Fill the wording-check line (every sentence within the claims allowed) in P (blocked: T012)

## Phase 5: Polish

- [X] T014 Write `specs/rp-219-local-qwen-formats/status.md`
- [X] T015 Run quickstart steps 1-5 on P

## Dependencies

T001 → T002 → T003-T007 (same file, in sequence) → T008 → T014 → T015. T010 → T009 → T011 → T012 → T013.

## Implementation strategy

MVP = US1 now (outcome blind); US2 after T6 on released binaries.
