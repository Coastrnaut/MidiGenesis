# Feature Specification: Autonomous album production loop

**Feature Branch**: `feat/mg-763-768-auto-cli-mglfix`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-768 (R6-103). Autonomous album production loop. Why: theme T19 (Long-form and album coherence instruments); informs paper reasons C18-R1, C18-R2, C18-R3, C18-R4 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: album palette, transformed motif reuse, order and duplication become constraints that an autonomous run satisfies and checks, not only declares (C18-R1..R4). Basis: Self-Refine applied at album scale (Madaan et al. 2023, doi:10.48550/arXiv.2303.17651) with album checks from Neto et al. 2025, doi:10.1371/journal.pone.0316963 and Bittner et al. 2017, doi:10.5281/zenodo.1417027. Acceptance: on mock-scripted albums the loop repairs a planted seam or duplicate fault by changing only the located track; album constraints that held stay held; the run is byte-identical on rerun and never promotes. Failure that must be detectable: a repair changes an unlocated track, an album constraint that held is broken, or the loop promotes."

**Ledger scope**: Album-level loop on a draft branch: run the R6-091 song loop per track with the bible and relation plan as context, then album checks (motif map coverage over chance, relations and seams, R6-056 palette and harmonic signature, near-duplicate guard, sequencing percentile); locate each album fault to one track or one seam and repair only that track (other tracks locked), re-check every album constraint that held before, and stop by the R6-092 rules applied at album level (album budget split per track, recorded); one decision log per album; no promotion; exposed as `midigenesis_ws studio auto album --json` (handler src/cli/studio_auto_album.cpp in the R6-096 `auto` group, R6-061 exit classes, verdict in the JSON `outcome` field). Tests: `core.r6_auto_album_loop`, `core.r6_auto_album_locality`, `cli.r6_auto_album`. Predecessors: MG-758, MG-761, MG-762, MG-764, MG-767, MG-703 (motif map), MG-759 (relations), MG-765 (sequencing), MG-746 (duplicates), MG-695 (palette), MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Order of work? → A: Tracks in plan order, then album checks, then repairs; at most 3 album passes by default (FR-002, FR-005).
- Q: Palette check? → A: Calls the R6-056 palette check (MG-695); this feature does not reimplement it (FR-003).
- Q: Provider calls? → A: None: plans come from frozen MGL files (R6-004 songs or recorded LLM plans), the deterministic mock provider (R6-032, label mock) is a test fixture only, 0 USD, zero outbound connections; offline-engine outputs are mechanism results, never model results; a paid or live-local arm is an optional extension (not part of pass; needs a new owner cap) (FR-010).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).
- Q: How are the other tracks kept unchanged during a repair (implement 2026-12-06, reversible lead decision)? → A: Each track lives on its own draft branch `auto-album/run-N/<id>` and a repair writes only a new branch `auto-album/run-N/<id>/p<pass>` of the located track, so no other track can change; this isolation by branch stands in for workspace track locks (the song service has no per-track lock that spans branches) and is checked by the other tracks' head hashes. The person's locks (`locked` in the album brief) select `lock` (FR-004).
- Q: Where does the CLI handler live (implement 2026-12-06, reversible lead decision)? → A: `studio auto album` is registered in src/cli/studio_auto.cpp beside the MG-767 group, so it shares that group's budget, stop and provider parsing; no separate studio_auto_album.cpp.
- Q: Which album budget fields apply to repairs? → A: Pass 0 gives each track its share; repairs spend from what the album budget has left. `budget_requests` applies only when tracks have mock scripts (offline repairs send no request) (FR-005).
- Q: What counts as album-level improvement for patience? → A: More album checks satisfied after a pass (ties: fewer located album faults); default album patience 1 pass (lead default, reversible) (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Produce an album autonomously and check it as an album (Priority: P1)

An experiment runner gives an album brief (the bible: palette, motifs, relation plan, track plans) and starts an album run. The loop runs the song loop for each track in plan order on one draft branch, then runs the album checks (motif map coverage over chance, relations and seams, palette and harmonic signature, near-duplicate guard, sequencing percentile) and records each result.

**Why this priority**: album coherence must be a checked constraint, not only a declaration (C18-R1..R4).

**Independent Test**: A mock-scripted album with all constraints satisfiable: the run ends `satisfied` with every album check recorded and every track on the draft branch.

**Acceptance Scenarios**:

1. **Given** a 4-track mock-scripted album brief, **When** the album run starts, **Then** each track's song loop runs in plan order and the album checks run once all tracks are staged.
2. **Given** all album checks pass, **When** the run ends, **Then** the outcome is `satisfied`, the main branch is unchanged and one decision log exists for the album.
3. **Given** the album budget, **When** the run starts, **Then** the per-track split is recorded in the log before the first track runs.

---

### User Story 2 - Repair only the located track (Priority: P1)

When an album check fails, the loop locates the fault to one track or one seam (MG-763 album codes), locks every other track, repairs only that track, and re-checks every album constraint that held before; a repair that breaks a constraint that held is rejected.

**Why this priority**: a repair that changes an unlocated track or breaks a held constraint undoes album work (the failure the acceptance names).

**Independent Test**: Planted seam fault and planted near-duplicate fault in mock-scripted albums; compare every non-located track's content hash before and after; re-check held constraints.

**Acceptance Scenarios**:

1. **Given** an album with a planted near-duplicate between tracks 2 and 3, **When** the loop runs, **Then** the fault is located to track 3 (`auto.album.duplicate`), only track 3 changes, and the duplicate flag clears.
2. **Given** a planted seam fault between tracks 1 and 2, **When** the loop runs, **Then** it is located to the seam (`auto.album.relation`), the repair changes only the later track of the pair, and tracks 1, 3 and 4 keep their hashes.
3. **Given** a repair candidate that would break a constraint that held, **When** it is re-checked, **Then** it is rejected (`held_broken`) and logged, and the album keeps its previous state.
4. **Given** any album run, **When** the run ends, **Then** every constraint that held after the first album check still holds.

---

### User Story 3 - Album runs are reproducible, bounded and never promote (Priority: P1)

An album run stops by the MG-761 rules applied at album level (album budget split per track, album patience, at most 3 album passes) with the rule named as outcome; two runs with identical inputs give byte-identical results; nothing promotes. `midigenesis_ws studio auto album --json` exposes it.

**Why this priority**: E31 and E32 run through this command; non-repeatable or promoting runs would void them.

**Independent Test**: Run the same mock-scripted album twice and compare; run the CLI and check the envelope, exit codes and main head.

**Acceptance Scenarios**:

1. **Given** identical inputs, **When** the album run is repeated on a copy, **Then** the result JSON and decision log are byte-identical.
2. **Given** an album whose fault cannot be repaired, **When** 3 album passes have run, **Then** the outcome is `max_album_passes` (exit 0).
3. **Given** `studio auto album --json`, **When** it runs, **Then** it returns the `mg.studio.cli/1` envelope with `result.outcome`, exits only with R6-061 classes, and main never changes.

### Edge Cases

- A track whose song loop ends without satisfying its own checks is still staged; the album checks run and the track's outcome is recorded.
- A fault located to a locked track (the person's lock) is not repaired; it is logged `lock` and counted.
- A seam fault whose later track is locked is repaired on the earlier track if unlocked, otherwise logged `lock`.
- Seam metrics are E29/E31 held-out guards: a seam fault is reported and counted but the repair objective never optimises a seam metric directly; the repair re-realises the located track and the seam is only re-checked.
- An album with fewer than 2 tracks has no album-level relations, seams or duplicates (`not_applicable`).
- An album brief with no track plans ends at once with outcome `no_tracks` (exit 0), no draft change and one decision log holding only the budget record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album loop MUST work on one draft branch; it never promotes; promotion stays the person's explicit `promote`.
- **FR-002**: The loop MUST run the MG-758 song loop for each track in plan order with the bible and relation plan as context, then the album checks, then repairs; at most 3 album passes by default (1..10).
- **FR-003**: Album checks MUST call the existing functions: motif map coverage over chance (MG-703), relations and seams (MG-759), palette and harmonic signature (MG-695), near-duplicate guard (MG-746), sequencing percentile (MG-765); none is reimplemented.
- **FR-004**: Each failed album check MUST be located by the MG-763 album codes to one track or one seam; the repair MUST change only the located track (all other tracks locked for the repair) and MUST be rejected if any constraint that held before fails afterwards (`held_broken`). Each repair is logged with one reason: `accepted` (no held constraint broken and the located fault cleared or the album has more checks satisfied, ties: fewer located album faults), `held_broken`, `not_better` (no held constraint broken but neither the located fault cleared nor the album improved; the draft is reverted to the pre-repair revision as for `held_broken`) or `lock` (the track to repair is locked by the person; nothing changes).
- **FR-005**: Stop rules MUST be the MG-761 rules at album level: album budget (evaluations, requests, seconds, cost) split per track in plan order (equal shares, remainder to the last) and recorded; album patience (default 1 pass without more album checks satisfied, ties broken by fewer located album faults); maximum album passes; cancellation; the rule name is the outcome (`satisfied`, `patience`, `max_album_passes`, `budget_*`, `cancelled`, `no_tracks`).
- **FR-006**: One MG-762 decision log MUST cover the album (album run number; track runs referenced), with album check results and located faults (codes) per pass.
- **FR-007**: Runs MUST be deterministic: identical inputs give byte-identical result JSON and decision log; each repair's seed derives only from the run seed, the pass number and the track's plan index, and no wall-clock value enters a result or record.
- **FR-008**: `midigenesis_ws studio auto album --project P --album-brief <json> [--scripts <json>] --provider offline|mock --budget <json> --stop <json> --seed N --json` MUST be in the `auto` group (handler in src/cli/studio_auto.cpp, see Clarifications), R6-061 exit classes only, verdict in `result.outcome` with exit 0; provider and budget refusals as in MG-767.
- **FR-009**: The album loop MUST live in mg_core composer (`AutonomousAlbum`), Qt-free; the CLI handler only parses, calls and serialises.
- **FR-010**: Offline only: no provider call beyond the mock fixture, zero outbound connections, 0 USD, no credentials or transcripts in results or records.

### Key Entities

- **Album brief**: bible (palette, motifs), relation plan, track plans (MGL), order, budget.
- **Album pass**: album check results, located faults, repairs (track, accepted or rejected with reason).
- **Album run**: outcome, passes, per-track runs, budget split, held constraints, decision-log run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted seam and planted duplicate mock albums, 100% of repairs change only the located track (0 hash changes elsewhere) and the planted fault clears (2/2).
- **SC-002**: In 100% of test runs every constraint that held after the first album check still holds at the end.
- **SC-003**: Repeated runs are byte-identical (result and log) and main never changes (0 promotions).
- **SC-004** (test map: US1 and US3 core part -> `core.r6_auto_album_loop`; US2 -> `core.r6_auto_album_locality`; US3 CLI -> `cli.r6_auto_album`; evidence: ctest logs and album decision-log samples under tests/r6/autonomy/album/): `ctest --preset windows-msvc-release -R "^(core\.r6_auto_album_loop|core\.r6_auto_album_locality|cli\.r6_auto_album)$"` passes.

## Assumptions

- Album briefs are the R6-004 album briefs (the 12 that E31 uses) plus mock-scripted albums with planted faults built in the tests.
- Album storage uses the existing src/workspace album code (album_store.cpp); the draft branch holds all tracks.
- Implementation waits for MG-703, MG-746, MG-759, MG-765 and MG-767 on main (pipelined rule).
