# Tasks: Q10 lineage and the independent note multiset (RP-198)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/q10-input-files.md, quickstart.md
**Folder**: `docs/lab/research-review-audit/agents-1210b/q9-q11/` (`Q/` below)
**Tests**: none as code; validation by quickstart.md.
**Blocked tasks**: marked **BLOCKED**; they stay unticked.

## Phase 1: Setup

- [X] T001 Confirm `Q/` exists (created by RP-197) and that no q10 file exists yet.

## Phase 2: Foundational

- [X] T002 Re-read b98 §2, b108 §Q10, b85r6 §5.2 and design v6.5 §7; quote the v6.5 §7 line listing the five origins (file, commit) for `Q/q10-rule.md` §9.

## Phase 3: User Story 1 - frozen Q10 rule (P1)

- [X] T003 [US1] Write `Q/q10-rule.md` §1-§5 (scope; origins and `unattributed` per research D1; Q10 rule; raw records and NE5' rebuild; sidecar check).
- [X] T004 [US1] Write `Q/q10-rule.md` §6-§10 (cause classes in decision order per research D2; precedence "model-caused primary, instrument flag still counts for no-go"; no-go counts instrument + ambiguous, sensitivity excludes only instrument; design quote; departures and limits).

## Phase 4: User Story 2 - planted cases (P1)

- [X] T005 [US2] Write `Q/q10-cases.md` rows Q10-B01..B13 (b85r6 §5.2, mapped origin names).
- [X] T006 [US2] Add R7 variant rows Q10-R7-1a..R7-7b (b98 §2.4), one row per variant.
- [X] T007 [US2] Add b108 (a)-(c) cross-references, the label-swap row, ambiguous cases (>= 2), a P+ sidecar case, and the counts by source and cause in `Q/q10-cases.md`.

## Phase 5: User Story 3 - pilot no-go (P2)

- [X] T008 [US3] Add two dry-run pilot report cases (one instrument failure -> no-go; zero -> go on this criterion) to `Q/q10-cases.md`.

## Phase 6: Polish

- [X] T009 Write `specs/rp-198-q10-lineage-independent-multiset/handoff-engineering.md` (MG-1149 NE5' and classifier; MG-1134 sidecar AC; design keep-note for the RP-190 writer) with hashes.
- [X] T010 Hash both files, run quickstart steps 1-8 and write `specs/rp-198-q10-lineage-independent-multiset/status.md`.
- [ ] T011 **BLOCKED (MG-1149 `q10-classifier-report.json`)** Compare the checker report row by row with `Q/q10-cases.md` and record matches in status.md.
- [ ] T012 **BLOCKED (RT, non-writer)** RT PASS record naming both hashes.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. T011 after MG-1149; T012 after T010.

## Parallel opportunities

None worth splitting (one writer, two files).

## Implementation strategy

MVP = US1 + US2. Then the no-go cases and handoff.
