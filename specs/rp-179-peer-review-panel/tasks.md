# Tasks: Peer-review panel pass over the 20 paper claims (RP-179)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in `specs/rp-179-peer-review-panel/`.
Paths below are relative to `docs/lab/paper/` unless they start with `specs/` or `out/`.

## Phase 1: Setup

- [x] T001 Write the metering tool `tools/oa.py` per contracts/oa-tool.md (search, cites, get, budget, selftest; caps 0.60/0.10/0.03; log `peer-review/oa-calls.jsonl`)
- [x] T002 Run `python -I tools/oa.py selftest` and one free `get` call; confirm the log line holds no key or header
- [x] T003 [P] Write `peer-review/BRIEF-reviewer.md` (persona, assigned claims, files to read, search order, caps, output contract, rules)
- [x] T004 [P] Write `peer-review/BRIEF-verifier.md` (independent re-open of each candidate, review-round15 schema, rules)

## Phase 2: Foundational

- [x] T005 Grade all 20 claims before the pass on the A-D rubric from current files and record them in `peer-review/claim-strength.md` (grade_before column, one-line basis each)

## Phase 3: User Story 1 + 2 - six referees with metered search (P1)

**Goal**: six reports with objections, candidates and grade proposals. **Independent test**: each report file stands
alone; every claim covered twice; oa.py budget within caps.

- [x] T006 [P] [US1] MIR referee: `peer-review/mir.md`, `peer-review/mir.json` (C01 C02 C03 C13 C15 C16 C17 C18)
- [x] T007 [P] [US1] LLM-agents referee: `peer-review/agents.md`, `peer-review/agents.json` (C01 C04 C05 C06 C11 C12)
- [x] T008 [P] [US1] HCI and co-creativity referee: `peer-review/hci.md`, `peer-review/hci.json` (C04 C07 C08 C09 C15 C17 C18 C19)
- [x] T009 [P] [US1] Statistics and reproducibility referee: `peer-review/stats.md`, `peer-review/stats.json` (C02 C06 C13 C14 C16 C20, sections 4-5)
- [x] T010 [P] [US1] Software systems referee: `peer-review/systems.md`, `peer-review/systems.json` (C07 C08 C09 C10 C11 C12 C19 C20)
- [x] T011 [P] [US1] Ethics, law and creative practice referee: `peer-review/ethics.md`, `peer-review/ethics.json` (C03 C05 C10 C14 C18 C19, framing)
- [x] T012 [US2] Lead check: `python -I tools/oa.py budget` within caps; claims coverage >= 2 per claim; JSON files parse; abstract-only candidates carry no finding

## Phase 4: User Story 3 - independent verification (P1)

**Goal**: every candidate re-opened by a different agent. **Independent test**: each candidate has a round-15 entry.

- [x] T013 [P] [US3] Verifiers for mir and ethics: `lit/review-round15-mir.json`, `lit/review-round15-ethics.json`
- [x] T014 [P] [US3] Verifiers for agents and systems: `lit/review-round15-agents.json`, `lit/review-round15-systems.json`
- [x] T015 [P] [US3] Verifiers for hci and stats: `lit/review-round15-hci.json`, `lit/review-round15-stats.json`

Lead decision 2026-12-04 (reversible): one verifier agent per field, started as soon as that field's report lands,
instead of three verifiers after all six reports; independence is unchanged (no verifier wrote a report).
- [x] T016 [US3] Lead check: every candidate has a verdict; rejected candidates listed in `peer-review/objections.md` with the effect on their objection

## Phase 5: User Story 4 - answers and strength (P1)

**Goal**: every major objection answered in the argument; strength recorded. **Independent test**: objections.md has
an answer type for every major objection; claim-strength.md has 20 before/after rows.

- [x] T017 [US4] Merge duplicate objections into `peer-review/objections.md` (id, reviewers, target, severity, verified basis, answer type, change)
- [ ] T018 [US4] Add verified support links and contrary entries to `lit/CXX.json` (links with the round-15 reviewer; contrary entries with bearing and redteam_note "RP-179 <objection id>")
- [ ] T019 [US4] Answer every major objection in `lit/CXX.json` (revised_text or revised_claim where narrowed, wording_log entry, redteam_response or review_response note)
- [ ] T020 [US4] Run `python -I tools/integrate.py`; fix any error; confirm new links count only with round-15 entries
- [ ] T021 [US4] Fill grade_after, strongest objection, answer and remaining weakness in `peer-review/claim-strength.md`
- [ ] T022 [US4] Add manuscript subsection "7.1 Objections from a simulated review panel" in `manuscript.md` and bring changed claim wording into the manuscript where the claim text appears

## Phase 6: Polish

- [ ] T023 Run the paper checks (`ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` from the worktree root, or the docs link check where the build is absent) and the T10 term grep
- [ ] T024 Update `ledger.json` RP-179 (evidence, status), `specs/rp-179-peer-review-panel/status.md`, tick tasks; commit and push per phase

## Dependencies

T001-T002 before T006-T011; T003-T004 before agents; T005 before T021; T006-T011 before T012-T015; T013-T015 before
T016-T019; T020 after T018-T019; T022 after T021.

## Parallel examples

- T006..T011 run as six agents at once (disjoint files and download folders `out/rp179/<field>/`).
- T013..T015 run as three agents at once; each verifier gets fields it did not review.

## Implementation strategy

MVP: T001-T012 (reports exist, budget safe). Then verification and integration. The budget may end before all
reviewers search: reviewers continue on full text already found and say so in their search record.
