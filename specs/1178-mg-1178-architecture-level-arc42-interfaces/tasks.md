# Tasks: Architecture level (arc42, interfaces)

**Input**: Design documents from `specs/1178-mg-1178-architecture-level-arc42-interfaces/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/architecture-rules.md, quickstart.md

**Parked**: no task starts before rc.2, the owner's unpark and MG-1177. Tests are the planted fixtures, written first.
Nothing here is a CMake target, build, test-preset or gate step; nothing under `specs/`, `src/` or `tests/` changes.

## Phase 1: Setup

- [ ] T001 Create the six fixture folders `manual/metamodel/fixtures/arch-unmapped/`, `arch-stale-gap/`, `arch-no-interface/`, `arch-unknown-interface/`, `arch-high-risk/`, `arch-decision/`, each with `expected.txt` naming `req-unmapped`, `gap-stale`, `interface-unknown`, `interface-unknown`, `risk-design`, `decision-fields` (FR-010)
- [ ] T002 Refresh `manual/architecture/interfaces.tsv` by hand from a built tree's `--list-commands` output (MG-1168) and the MCP tool list: first line "# built <commit>", columns `name`, `kind` (one of "command, mcp-tool, library, file-format, check"), `tool`; commit it as a reviewed change (FR-003)

## Phase 2: Foundational

- [ ] T003 Raise `manual/metamodel/metamodel.toml` to version 4 with a change note naming MG-1178: component `design` fields `responsibility`, `location`, `interfaces`, `risk` (one of "low, medium, high"), `risk_reason`; `decision` fields `context`, `consequences`, `status` (one of "proposed, accepted, superseded"); optional `req` field `component_gap`; the six rules of contracts/architecture-rules.md (FR-011)
- [ ] T004 Add `--interfaces FILE` (default `manual/architecture/interfaces.tsv`) to `manual/_env/rules.py` and pass it from the `rules` step of `manual/_env/docs.py`; add the notice `interfaces-stale` when the table's built commit is not an ancestor of the commit being checked (never a pass for a missing interface) (FR-011)

## Phase 3: User Story 1 - Every pilot system requirement maps (P1)

**Independent test**: `arch-unmapped` and `arch-stale-gap` fail as expected; the real pilot shows 0 `req-unmapped` (SC-001).

- [ ] T005 [US1] Add rules `req-unmapped` (pilot or accepted-wave system `req` with neither a `satisfies` link nor `component_gap`) and `gap-stale` (both) to `manual/_env/rules.py` (FR-001)
- [ ] T006 [US1] Write the building block view of `manual/architecture/architecture.md`: one component `design` record per pilot component with `satisfies` links to the MG-1177 system requirements; set `component_gap` with a plain reason on any requirement no component meets (FR-001, FR-008)

## Phase 4: User Story 2 - Components and interfaces (P1)

**Independent test**: `arch-no-interface` and `arch-unknown-interface` fail; every pilot component names a known interface (SC-002).

- [ ] T007 [US2] Add rule `interface-unknown` (component with no interface, or an interface name missing from the table) to `manual/_env/rules.py` (FR-002, FR-003)
- [ ] T008 [US2] Fill each component's `responsibility`, `location` (repository path) and `interfaces` in `manual/architecture/architecture.md` (FR-002)

## Phase 5: User Story 3 - arc42 skeleton and risk-based depth (P2)

**Independent test**: `arch-high-risk` and `arch-decision` fail; the page has all twelve headings in order (SC-003, SC-004).

- [ ] T009 [US3] Add rules `risk-design`, `decision-fields` and `arc42-order` to `manual/_env/rules.py` (FR-004, FR-005, FR-006)
- [ ] T010 [US3] Write the twelve arc42 headings of `manual/architecture/architecture.md` in the FR-005 order, with "not yet written" in empty sections and no arc42 template text (FR-005)
- [ ] T011 [US3] Set each component's `risk` and `risk_reason`, marking "high" every component that handles credentials, consent, outbound connections, spend, file writes outside the project or MIDI timing arithmetic; add at least one detailed-design `design` record refining each high component (FR-004)
- [ ] T012 [US3] Write the pilot's architecture decisions as `decision` records with context, decision, consequences and status in the architecture decisions section (FR-006)

## Phase 6: Polish

- [ ] T013 Add the count line "requirements N, mapped M, gaps G, components C, interfaces I, high risk H, detailed D, decisions K" to the rule check (FR-007)
- [ ] T014 Run quickstart steps 1-3; record the count line and the run time (under 5 s) in the commit message and gate evidence log (SC-001..SC-005, FR-007)
- [ ] T015 Confirm `git diff --name-status` shows no change under `specs/`, `.autonomy/`, `src/`, `tests/` or build files, that no path read holds "holdout", and that no product build file names `manual/architecture` (FR-009)
- [ ] T016 Record the Wave 4 hand-over: each later subsystem repeats T006, T008, T011 and T012 for its own requirements without changing accepted earlier records (FR-008)

## Dependencies

- T001-T002, then T003-T004; US1, US2 and US3 rule tasks (T005, T007, T009) touch one file, so run them one after the other; content tasks T006, T008, T010-T012 follow their rules; Polish last.

## Parallel example

T001 and T002 together; T010 (headings) beside T005 (rule).

## Implementation strategy

MVP: T001-T008 (mapping and interfaces). Then arc42 skeleton, risk depth, decisions and polish.
