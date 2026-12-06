# Feature Specification: Fault locator and failure taxonomy

**Feature Branch**: `feat/mg-763-768-auto-cli-mglfix`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-763 (R6-094). Fault locator and failure taxonomy. Why: theme T18 (Autonomous song production loop with guards); informs paper reasons C05-R1, C06-R1, C12-R4 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the loop repairs a located fault rather than regenerating blindly, and every failure is counted by type (C05-R1, C06-R1, C12-R4). Basis: Tyen et al. 2024, doi:10.18653/v1/2024.findings-acl.826 (correction succeeds when the error location is given); Cemri et al. 2025, doi:10.48550/arXiv.2503.13657 (failure taxonomy for multi-agent LLM systems). Acceptance: each planted musical fault from R6-018 and each process fault from the mock scripts is located to the planted place and code (exact match on the answer key); unknown failures get code `unclassified` and are counted, never dropped. Failure that must be detectable: a planted fault is located to the wrong place or code, or a failure is dropped from the counts."

**Ledger scope**: A frozen failure taxonomy with stable codes in two families. Musical-check faults: tempo/metre, key (realised), length, section count or order, chord fit, register collision, recurrence over ceiling (R6-012), seam (R6-014), palette and duplicate (album, R6-099..R6-102). Process faults: provider refusal, malformed reply, lint failure, timeout, budget stop, lock refusal, stale revision, no candidate, re-check refusal. The locator maps each failed check to a location (track, section, bar range, or album seam) and a repair target; every fault in the decision log carries its code; `midigenesis_ws studio auto faults --json` (MG-767) reports counts per code per run. Tests: `core.r6_auto_fault_locator`, `core.r6_auto_failure_taxonomy`. Predecessors: MG-758 (loop and its locator interface), MG-675 (R6-018 planted transforms), MG-681 (R6-036 seeded-fault set and answer key), MG-703 (album motif map), MG-746 (album near-duplicate guard), MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: When is the taxonomy frozen? → A: Before E29; later codes are additions with a version bump, never renames (FR-008).
- Q: What happens when several checks fail? → A: Locate all; repair the highest in the lexicographic order (hard constraint first, earliest bar first); the rest stay logged (FR-004).
- Q: How does this relate to R6-036 (MG-681)? → A: R6-036 is the labelled seeded-fault set; this locator is the product component the loop uses and is scored on its answer key (FR-003, SC-001).
- Q: (Implement, 2026-12-06, reversible lead decision) What if a planted recurrence run touches bars that already repeated the source bar exactly in the unfaulted song? → A: On the song alone those bars cannot be told apart from the planted copies (2 of 24 recurrence entries: main-02, main-19). Such a location counts as located when it is one `auto.music.recurrence` fault on the key's track whose range contains the key's bars and every extra bar is unchanged by the plant and an exact copy of the source bar; the check reports these separately as indistinguishable (FR-003, SC-001).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each musical fault is located to its place and code (Priority: P1)

An experiment runner hands the locator the check results of a song that carries one planted fault from the seeded-fault set (wrong chord tone, register collision, broken section count, tempo drift, recurrence over ceiling). The locator names the fault's taxonomy code and its location (track and bar range, section, or the whole song for a song-level fault) and a repair target, matching the answer key exactly.

**Why this priority**: a repair aimed at the wrong place or the wrong kind of fault is blind regeneration with extra steps (C05-R1).

**Independent Test**: For every non-refused pair of the seeded-fault answer key, run the checks on the faulted song and compare the locator's code and location with the key.

**Acceptance Scenarios**:

1. **Given** a song with a planted `wrong_chord_tone` fault on track KEYS in bar 20, **When** the locator runs, **Then** it reports code `auto.music.chord_fit`, track KEYS, bars 20..20, repair target `track_bars`.
2. **Given** a song with a planted `register_collision` fault, **When** the locator runs, **Then** it reports `auto.music.register_collision` with the faulted (non-bass) track and the 2-bar window of the key.
3. **Given** a planted `broken_section_count` fault, **When** the locator runs, **Then** it reports `auto.music.sections` located to the removed last bar of the shortened section (key: bar = bar_last = the removed bar, its section).
4. **Given** a planted `tempo_drift` fault, **When** the locator runs, **Then** it reports `auto.music.tempo` located to the drifting section's bar range (song-level, no track).
5. **Given** a planted `recurrence_over_ceiling` fault with the key's ceiling, **When** the locator runs, **Then** it reports `auto.music.recurrence` on the top-voice track over the 3 copied bars (key: bar..bar_last, after the source bar).
6. **Given** a song from the same set with no planted fault (the unfaulted input), **When** the locator runs, **Then** it reports no fault of the planted classes for that song (no false location of the planted kind).

---

### User Story 2 - Each process failure is coded and counted (Priority: P1)

A runner runs the mock-scripted loop runs (provider refusal, malformed reply, lint failure, timeout, budget stop, lock refusal, stale revision, no candidate, re-check refusal). Every failure step of each run carries exactly one taxonomy code, and the per-run counts by code add up to the number of failure steps.

**Why this priority**: failures that are not counted by type cannot be compared across arms (C06-R1, C12-R4).

**Independent Test**: For each mock script with a planted process fault, compare the coded failures with the script's expected codes; sum the counts.

**Acceptance Scenarios**:

1. **Given** a mock script whose provider refuses the plan, **When** the run ends, **Then** its fault list holds one `auto.process.provider_refusal` and the counts show 1 for that code.
2. **Given** each of the nine process-fault scripts, **When** each runs, **Then** each planted failure has its own code (refusal, malformed, lint, timeout, budget stop, lock refusal, stale revision, no candidate, re-check refusal).
3. **Given** a failure the taxonomy does not know (a step refusal code outside the mapping), **When** it is classified, **Then** it gets `unclassified`, keeps its raw code, and is counted.
4. **Given** any run, **When** counts per code are summed, **Then** the sum equals the number of failed checks and failure steps of the run (none dropped).

---

### User Story 3 - The taxonomy is frozen and documented (Priority: P2)

A reader of the decision log or of `studio auto faults` looks up any code in one table: family (music, album, process), meaning, location kind and repair target. The table is versioned; a later code is an addition with a version bump, never a rename.

**Why this priority**: E29 compares failure counts across arms; a code that changes meaning between runs breaks the comparison.

**Independent Test**: The taxonomy test reads the published table and the library's list and requires them to be identical, with the version string and a frozen hash.

**Acceptance Scenarios**:

1. **Given** the library's code list, **When** compared with the contract table, **Then** they hold the same codes, families and location kinds.
2. **Given** a change to an existing code's name or meaning without a version bump, **When** the taxonomy test runs, **Then** it fails (frozen hash).

### Edge Cases

- Several failed checks in one evaluation: all are located and logged; the one to repair is the first in the fixed order (hard constraint first, then earliest bar, then track name, then code).
- A seeded-fault pair refused by the generator (`fault.no_*`) is not a fault and is not scored.
- A failed check with no bar information (a brief field such as key) is located to the whole song (`song` location).
- Album codes (palette, duplicate, motif coverage, relation/seam) are located to one track or one seam (pair of adjacent tracks); their checks come from MG-695, MG-703, MG-746 and MG-759 and are only classified here.
- A process failure has location kind `run` and repair target `none`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The taxonomy MUST define stable codes in three families: music (`auto.music.tempo`, `auto.music.metre`, `auto.music.key`, `auto.music.length`, `auto.music.sections`, `auto.music.chord_fit`, `auto.music.register_collision`, `auto.music.recurrence`, `auto.music.seam`, `auto.music.located`), album (`auto.album.palette`, `auto.album.duplicate`, `auto.album.motif_coverage`, `auto.album.relation`) and process (`auto.process.provider_refusal`, `auto.process.malformed_reply`, `auto.process.lint_failure`, `auto.process.timeout`, `auto.process.budget_stop`, `auto.process.lock_refusal`, `auto.process.stale_revision`, `auto.process.no_candidate`, `auto.process.recheck_refusal`), plus `unclassified` (24 codes in all); taxonomy version `mg-763/1`.
- **FR-002**: Each code MUST state its family, meaning, location kind (`track_bars`, `section`, `song`, `album_track`, `album_seam`, `run`) and default repair target.
- **FR-003**: The locator MUST map every failed check of an evaluation to one located fault: code, location (track, section, first and last bar, or seam pair) and repair target; for the five seeded-fault classes the location MUST equal the answer key's fields exactly: `track` (null for the song-level classes broken_section_count and tempo_drift), `bar`, `bar_last` and `section` (every entry has one). The one exception is a recurrence run next to unplanted exact repeats of the source bar (Clarifications 2026-12-06): the location may extend over those repeats and is counted as indistinguishable, not exact.
- **FR-004**: When several faults are located, all MUST be returned in the fixed order (hard constraint first, then earliest first bar, then track, then code); the loop repairs the first and logs the rest.
- **FR-005**: Every failure step of a loop run (refusals, malformed replies, re-check refusals, budget stops and the others of FR-001's process family) MUST be classified to exactly one process code from its step kind and refusal code; anything not mapped is `unclassified` with its raw code kept.
- **FR-006**: Every fault the loop logs MUST carry its taxonomy code in the decision log record (MG-762 schema, `fault.code`), so the counts per code per run can be computed from the log alone.
- **FR-007**: A per-run count function MUST return counts per code whose sum equals the number of located faults plus classified failure steps of the run (nothing dropped); `studio auto faults --json` (MG-767) prints it. A located or counted fault is data in the run record, never an error result or a process exit code.
- **FR-008**: The taxonomy MUST be frozen: the table in the contract, the library's code list and a frozen sha256 of the canonical table agree; a later code is an addition with a version bump, never a rename or removal.
- **FR-009**: The locator MUST be offline, deterministic and part of the Qt-free core; it makes no provider call, costs 0 USD and records no credentials or transcripts.

### Key Entities

- **Failure code**: code, family, meaning, location kind, default repair target.
- **Located fault**: code, location (kind, track, section, first bar, last bar, seam pair), repair target, source check id or step, raw code.
- **Fault counts**: run id, counts per code, total.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the non-refused seeded-fault pairs (up to 120: 24 songs x 5 classes) are located with the key's code and location (exact match, or for recurrence the indistinguishable extension of Clarifications 2026-12-06, counted and reported separately), and 0 of the 24 unfaulted inputs gets a fault of the five planted codes.
- **SC-002**: 100% of the nine planted process faults in the mock scripts get their expected code (9/9); the unknown-failure probe gets `unclassified` (1/1).
- **SC-003**: In 100% of test runs the per-code counts sum to the number of faults and failure steps (no drop).
- **SC-004**: The contract table, the library list and the frozen hash agree; a planted rename is detected (1/1).
- **SC-005** (test map: US1 and US2 -> `core.r6_auto_fault_locator`; US3 -> `core.r6_auto_failure_taxonomy`; evidence: their ctest log): `ctest --preset windows-msvc-release -R "^(core\.r6_auto_fault_locator|core\.r6_auto_failure_taxonomy)$"` passes.

## Assumptions

- The seeded-fault set and answer key of MG-681 (tests/r6/faults/) are the scoring data; R6-018 planted transforms (MG-675) are its generator library.
- Album checks are computed by their own features (MG-695 palette, MG-703 motif map, MG-746 duplicates, MG-759 relations); this feature only classifies and locates their results. Their codes are real once those features are on main; implementation waits for MG-703 and MG-746.
- The loop's existing `FaultLocator` interface (MG-758) is kept; the new locator is its default.
