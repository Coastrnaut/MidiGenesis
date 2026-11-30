# Feature Specification: MG-288 Musical regression library

**Feature Branch**: `worktree-agent-abe3da7f7b44b00c3` (spec directory `288-mg-288-musical-regression-library`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-288 Musical regression library: Store original fixtures for good/bad contrasts, over-repetition, incoherence, empty tracks, awkward voice-leading and timing. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Tests show metric sensitivity and preserve intentional exceptions. Use existing MidiGenesis code and preserve historical gates. Lead direction: a regression library of original, hand-constructed musical cases with pinned, independently justified expectations (MIDI hashes, metric values within stated tolerances, structural properties) spanning generators, MGL compile, evolution and export; it must detect behaviour changes and make intentional updates explicit (versioned re-pin procedure with a reason recorded). Reuse existing fixtures and oracles where possible; never change an existing pinned hash. Qt-free (mg_core only), runs in the core-only preset."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, test-only additions, no rights or spend involved).

- Q: Where do pins live and how is the latest version chosen? → A: Text files `tests/fixtures/regression/library_vN.txt` (N = 1, 2, ...). Line 1 `# mg.regression pins version=N`, line 2 `# reason: <text>`, line 3 `# date: <YYYY-MM-DD>`, then one `case=<name> field=<field> value=<value>` line per expectation in library order. The check uses the highest N present; older files are kept unchanged and never read for comparison.
- Q: How are metric values compared and which tolerance applies? → A: Pinned as fixed 9-decimal strings plus the unknown flag; compared with absolute tolerance 1e-9 (stated in the pin header and docs). Hashes, counts and ticks compare exactly. Contrasts compare live values (not pins) with their stated margin.
- Q: How does a re-pin work and what is refused? → A: `regression_tool repin <repo> --reason "<text>"` writes `library_v(N+1).txt` from the current behaviour; it refuses (exit 2, nothing written) without a non-empty reason, and refuses (exit 3) if the target file exists. A behaviour change is accepted only when the new file is committed with its reason; contrasts and exception checks are not pinned values and cannot be re-pinned away (they must keep passing).
- Q: How are existing pinned hashes reused? → A: Generator cases reference round-1 songs by (preset, seed); the expected hash is read at check time from `docs/benchmarks/round1-baseline.json` and is never copied into the library pin file. A missing file or entry is an error (exit 1), never a skip.
- Q: How is detection of a behaviour change demonstrated without editing pins? → A: `regression_tool selftest <repo>` recomputes the library with one deliberate in-memory perturbation per kind (one note moved one tick, one metric expectation off by 1e-6, one engine seed changed, one case removed) and must report a mismatch for each; plus a CTest that checks a tampered copy of the pin file and must fail.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Metric sensitivity on contrasting musical cases (Priority: P1)

A maintainer changing an analysis metric wants a fixed set of small, original, hand-constructed musical cases
arranged as contrasts (a "good" reference against a deliberately flawed counterpart) covering over-repetition,
tonal incoherence, empty tracks, awkward voice-leading and timing problems. Each contrast states which metric
must move, in which direction and by at least how much, with the reason written next to the expectation.
If a metric change makes a metric blind to the planted flaw, the library fails and names the contrast.

**Why this priority**: This is the feature's acceptance ("tests show metric sensitivity"). Without contrasts
a metric could silently stop responding to the very defect it is documented to measure.

**Independent Test**: run the library check; every contrast reports the measured values of both cases and the
required direction and margin; deliberately weakening a case (for example, removing the repetition from the
over-repetitive case) makes the corresponding contrast fail.

**Acceptance Scenarios**:

1. **Given** the over-repetitive case and its varied counterpart, **When** the library is checked, **Then** repetition-sensitive metrics are higher on the over-repetitive case by at least the stated margin.
2. **Given** the incoherent (out-of-key, off-chord) case and its coherent counterpart, **Then** scale and chord-fit metrics are lower and dissonance higher on the incoherent case by at least the stated margins.
3. **Given** a case with declared but silent tracks, **Then** instrumentation coverage is lower than on the fully playing counterpart, and the number of empty tracks equals the hand-counted value.
4. **Given** the awkward voice-leading case (parallel octaves and fifths, voice crossing, large leaps), **Then** the parallel-perfect, crossing and leap metrics are higher than on the smooth counterpart.
5. **Given** the timing case (onsets displaced from the grid, ragged ensemble timing), **Then** the micro-timing and ensemble timing-deviation metrics are higher than on the quantized counterpart.

---

### User Story 2 - Intentional exceptions are preserved (Priority: P1)

A composer may intend what a metric would normally flag: planned ninths, idiomatic parallel fifths in a
power-chord riff, or swung eighths. The library pins that the documented exception mechanisms (declared chord
tensions, declared style, declared swing) keep accepting these cases, so a future change cannot silently turn
an intentional choice into a flagged error.

**Why this priority**: The acceptance explicitly requires preserving intentional exceptions.

**Independent Test**: each exception case is evaluated with and without its declaration; with the declaration
the metric or interpretation accepts it, without it the same material is flagged.

**Acceptance Scenarios**:

1. **Given** the planned-ninths case, **When** tensions are declared, **Then** its chord-tone measure is higher than without the declaration and reaches the hand-derived value.
2. **Given** the power-chord riff, **When** interpreted under the common-practice style, **Then** the parallel-perfect rate is "above" the advisory range; **When** interpreted under the electronic style (whose documented convention accepts parallel stacks), **Then** it is "within".
3. **Given** swung eighths with declared swing, **Then** the swing-aware rhythm descriptors equal those of the same rhythm written straight; without the declaration they differ.

---

### User Story 3 - Pinned behaviour across generation, MGL compile, evolution and export (Priority: P2)

A maintainer wants deterministic engine paths (song generation, MGL compilation, evolution operators and the
MIDI export) pinned by content hash and structural properties, so that any behaviour change, intended or not,
is detected. Existing pinned hashes (round-1 benchmark songs) are reused by reference and never re-pinned.

**Independent Test**: the check recomputes every pinned case and compares exactly; a change to any input of a
case produces a named mismatch.

**Acceptance Scenarios**:

1. **Given** the round-1 benchmark songs referenced by the library, **Then** their MIDI hashes equal the hashes already pinned in the round-1 baseline (read, never copied or rewritten).
2. **Given** the MGL reference plan compiled with a fixed seed, **Then** the MIDI hash and track count equal the pins.
3. **Given** a fixed small evolution run and fixed mutation and crossover operations on library cases, **Then** the resulting MIDI hashes and reported generation counts equal the pins.
4. **Given** every hand-constructed case, **Then** export to MIDI and re-import preserve every sounding track's notes and channel, a second export/import cycle reproduces the first re-export byte for byte, and the exported hash equals the pin. (The first export and the re-export after import are not byte-identical, because import does not reconstruct every score-only field; this was observed during implementation and is pinned honestly rather than claimed.)

---

### User Story 4 - Explicit, versioned re-pin (Priority: P2)

When a behaviour change is intended, the maintainer re-pins through an explicit procedure: a new pin version
is written next to the old one with a mandatory reason; the old version is kept unchanged; the check always
uses the highest version and reports which version and reason it is checking against.

**Independent Test**: re-pin without a reason is refused; re-pin never overwrites an existing version file;
a tampered pin file makes the check fail with a named mismatch.

**Acceptance Scenarios**:

1. **Given** no reason, **When** a re-pin is requested, **Then** it is refused with a usage error and nothing is written.
2. **Given** a reason, **When** a re-pin is requested, **Then** a new version file is written with the version number, the reason and the date, and the previous file is untouched.
3. **Given** a pin file with one altered expectation, **When** checked, **Then** the check fails and names the case and the field.

### Edge Cases

- A case whose metric is unknown (insufficient material) is pinned as unknown; a change from unknown to known (or back) is a mismatch.
- Floating-point metric values are compared with a stated absolute tolerance (1e-9) so Debug and Release agree; hashes and integers are compared exactly.
- A pin file missing a case, or containing a case the library no longer defines, is a mismatch (no silent drop or addition).
- A malformed pin line (unknown field, missing value) is an error naming the line.
- The round-1 baseline file missing or not containing the referenced song is an error, never a skipped check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The library MUST contain only original, hand-constructed (or deterministically generated by the project's own engines) musical cases; no copied melodies, songs or corpora.
- **FR-002**: The library MUST cover the categories good/bad contrast, over-repetition, incoherence, empty tracks, awkward voice-leading and timing, each with at least one contrast pair.
- **FR-003**: Each contrast MUST state the metric, the required direction, the minimum margin and a written justification independent of the measured value.
- **FR-004**: Each hand-constructed case MUST pin its exported MIDI hash, selected metric values (value, unknown flag) and hand-counted structural properties (track count, note count, empty-track count, end tick).
- **FR-005**: The library MUST include intentional-exception cases for declared chord tensions, declared style and declared swing, each checked with and without its declaration.
- **FR-006**: The library MUST pin deterministic engine paths: song generation (reusing round-1 pinned hashes by reference), MGL compile of the reference plan, evolution (mutation, crossover and a small evolution run) and MIDI export round trip.
- **FR-007**: The check MUST recompute every case, compare against the latest pin version, and fail with a list of named mismatches on any difference.
- **FR-008**: Re-pinning MUST require a non-empty reason, MUST write a new numbered version file, and MUST never overwrite an existing version file.
- **FR-009**: Existing pinned hashes and frozen baselines (round-1 benchmark, metric baseline v1, catalog fingerprints) MUST NOT be modified.
- **FR-010**: The library and its check MUST be Qt-free and network-free and MUST run in the core-only build as well as Debug and Release.
- **FR-011**: A self-test MUST show that the check detects a behaviour change (a perturbed case produces a mismatch) without editing any pin file.

### Key Entities

- **Regression case**: name, category, construction (hand-built score or engine invocation), pinned expectations.
- **Contrast**: pair of cases, metric, direction, margin, justification.
- **Exception check**: case, declaration, metric or interpretation, expected outcome with and without declaration.
- **Pin file version**: version number, reason, date, list of pinned expectation lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 6 categories and at least 12 contrast checks pass, each with its measured margin reported.
- **SC-002**: At least 3 intentional-exception checks pass with the declared/undeclared outcomes stated in User Story 2.
- **SC-003**: Engine-path pins cover generation, MGL compile, evolution and export (at least one each) and all match; round-trip property holds for every hand-built case.
- **SC-004**: A perturbed case, a tampered pin file and a reason-less re-pin each fail (3 of 3 negative checks).
- **SC-005**: The check runs identically in Debug, Release and the core-only build with zero mismatches; previously pinned hashes are byte-for-byte unchanged.

## Assumptions

- Contrast margins are chosen conservatively from the construction (for example, a single repeated bar vs eight distinct bars), not tuned to measured values; the measured values are recorded as evidence.
- Metric values are deterministic estimates; the library pins behaviour, not musical quality.
- The round-1 baseline JSON is the existing source of truth for the referenced song hashes.

## Non-Goals

- No listening tests, quality judgement or calibration of metric ranges (MG-273 territory).
- No change to any metric definition, generator or engine; this feature only adds tests and fixtures.
- No new CLI subcommand in the shipped product; the library is a test tool.
