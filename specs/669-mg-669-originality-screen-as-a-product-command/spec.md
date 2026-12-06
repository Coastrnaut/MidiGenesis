# Feature Specification: Originality screen as a product command

**Feature Branch**: `feat/mg-669-originality-screen`

**Created**: 2026-12-05

**Status**: Draft

**Input**: MG-669 (R6-008), theme T2 (Research instruments in CLI and MCP); informs paper reasons C19-R2, C19-R3
(inventory.md; moves no claim reason). Spec Kit prompts: docs/lab/round6/prompts.md#r6-008. Predecessors MG-644
(R6-001) and MG-662 (R6-061, studio CLI conventions).

## Clarifications

### Session 2026-12-05

- Q: Which threshold does the screen use? → A: Keep 0.35 as `uncalibrated` until experiment E04 reports; the report says so (FR-002: `threshold.status` is `uncalibrated` and `threshold.note` names E04). A `--threshold` value given by the caller is reported with status `caller_set`.
- Q: What wording does the report use? → A: Fixed text: near-literal screen; not a judgement of overlap risk or merit (FR-007; the exact statement is in the plan contract and checked by the goldens).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-012).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Screen a song against declared reference sources from the studio CLI (Priority: P1)

An experiment runner or agent has a song and one or more reference sources, each with a label and a declared
provenance (`original` or `approved:<note>`). They run `midigenesis_ws studio screen --score <song> --references
<manifest.json> --json` and get one `mg.studio.cli/1` envelope whose result names the detector and its version, the
threshold with its calibration status, every compared source with its label and declared provenance, every match with
its overlap, and a fixed statement that this is a near-literal screen, not a judgement of overlap risk or merit. The
verdict (`hit` or `clear`) is in `result.outcome` with exit 0.

**Why this priority**: the near-literal screen already exists in the engine but no product path calls it (claims-code
item 8, RP-168); without a command the paper cannot cite it as a product instrument.

**Independent Test**: `cli.r6_studio_screen` runs the real executables on fixed fixtures and compares the result with a
golden report.

**Acceptance Scenarios**:

1. **Given** a song and a manifest naming the same song as one reference source labelled `self` with provenance
   `original`, **When** `studio screen --score <song> --references <manifest> --json` runs, **Then** exit is 0,
   `result.outcome` is `hit`, the match for source `self` has overlap 1, and the report contains the detector name,
   detector version, threshold value 0.35 with status `uncalibrated`, and the source label `self` with provenance
   `original`.
2. **Given** the same song and a reference that is that song transposed up a perfect fourth (every pitch +5), **When**
   the screen runs, **Then** `result.outcome` is `hit` with overlap 1 and the report states the documented
   transposition rule (the detector compares intervals and duration ratios, so a transposed copy counts as the same
   material).
3. **Given** a reference with no melodic line in common with the song, **When** the screen runs, **Then**
   `result.outcome` is `clear`, `max_overlap` is below the threshold, and the source label and provenance are still
   reported.
4. **Given** `--threshold 0.9`, **When** the screen runs, **Then** the reported threshold value is 0.9 with status `caller_set` and the verdict
   uses it.
5. **Given** two runs on the same inputs (and one run through the Qt-free studio host), **When** the results are
   compared, **Then** they are byte-identical, and no output contains a directory path.
6. **Given** a missing `--references`, an unreadable manifest, a manifest that is not valid JSON or has the wrong
   schema, a manifest with no source, a reference whose provenance is not `original` or `approved:<note>`, an empty or duplicate label, or a
   threshold outside (0, 1], **When** the screen runs, **Then** it exits with the R6-061 code of that error class
   (usage 2, I/O 3, parse 4, validation 5), `ok` is false and no report is printed.
7. **Given** the legacy `midigenesis` executable, **When** `midigenesis studio screen` is called, **Then** it is not
   offered (no Round 6 alias).

---

### User Story 2 - Screen an opened project from MCP (Priority: P2)

An agent connected over MCP calls the read-only tool `score.screen` on an opened project or candidate with reference
melodies given inline (label, provenance, notes) and gets the same report as the CLI.

**Why this priority**: agents drive experiments over MCP; the same instrument must be reachable there.

**Independent Test**: `mcp.r6_screen` calls the tool through the registry in process.

**Acceptance Scenarios**:

1. **Given** an opened project and a reference whose notes are the project's own top line, **When** `score.screen`
   is called, **Then** the result carries the report with outcome `hit`, the detector name and version, the threshold
   and the source label and provenance.
2. **Given** a reference transposed by +5, **When** the tool is called, **Then** the outcome is `hit` per the
   transposition rule.
3. **Given** a reference with provenance `scraped`, or an empty `references` list, **When** the tool is called,
   **Then** the call fails with a diagnostic and no report; nothing in the session changes.
4. **Given** the registry, **When** tools are listed, **Then** `score.screen` is listed as read-only and the tool
   catalog document matches the registry.

---

### User Story 3 - The engine report and the GUI export (Priority: P3)

The engine builds the one report every caller prints, so the CLI, MCP and the GUI bundle export cannot disagree. The
GUI bundle export writes the report as `originality_screen.json` beside its other reports; the GUI has no reference
picker yet, so the exported report says that no reference source was given (outcome `not_screened`) while still naming
the detector, version and threshold.

**Why this priority**: the report shape is the contract; the GUI export makes the screen visible to people who never
use the CLI.

**Independent Test**: `core.r6_screen` checks the report builder and the bundle file on planted fixtures.

**Acceptance Scenarios**:

1. **Given** any input, **When** the report is built, **Then** it always contains `detector.name`,
   `detector.version`, `threshold.value`, `threshold.status` and, for every source, its `label` and `provenance`.
2. **Given** identical candidate and reference, **When** the report is built, **Then** the outcome is `hit`; **given**
   the reference transposed by +5 the outcome is `hit` with the same overlap; **given** unrelated material it is
   `clear`.
3. **Given** no sources, **When** the report is built, **Then** the outcome is `not_screened`, `sources` is empty and
   the detector, version and threshold are still present.
4. **Given** a bundle export with the screen enabled, **When** the bundle is written, **Then** it contains
   `originality_screen.json` with that report; **given** a bundle export without it, the bundle is unchanged.

### Edge Cases

- A reference line shorter than seven notes yields no n-grams; it is listed with `ngrams: 0` and cannot produce a
  match.
- Drum and percussion tracks are not screened (neither candidate nor reference).
- More than 64 sources, a manifest over 1 MiB, or a label over 128 characters is refused (usage or parse class).
- A reference file in MGL is realised with seed 1, so its notes are deterministic.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws studio screen` (and the Qt-free studio host) MUST run the existing near-literal screen on
  the song given by `--score`, `--input` or `--project` against the sources listed in `--references`, with an
  optional `--threshold` (default 0.35). There is no `midigenesis` alias.
- **FR-002**: Every report MUST contain the schema id, `kind: near_literal_screen`, the detector name and version, the
  n-gram length, the threshold value and status (`uncalibrated` for the default 0.35 until experiment E04 reports, `caller_set` when `--threshold` or the MCP `threshold` is given), the threshold rule,
  the transposition rule, the fixed statement and the engine's disclaimer.
- **FR-003**: Every compared source MUST be reported with its label and its declared provenance exactly as given, and
  for each of its screened lines the track name, note count and n-gram count. Labels and provenance are stored in the
  report, never discarded.
- **FR-004**: Every match MUST name the source label, its provenance, the reference line, the song track and the
  overlap (shared n-grams divided by the reference line's n-grams, rounded to 6 decimals); matches are ordered by
  overlap (descending), then source, reference line and track.
- **FR-005**: `outcome` MUST be `hit` when the largest overlap is at least the threshold, `clear` otherwise, and
  `not_screened` when no source was given (engine and GUI export only; the CLI and MCP refuse an empty source list).
- **FR-006**: Transposition rule: the detector compares pitch intervals (clamped to one octave) and duration-ratio
  classes, so a copy transposed by any interval yields the same overlap and is reported as a hit when the original is.
- **FR-007**: The fixed statement MUST say that this is a near-literal screen against the given reference sources only
  and not a judgement of overlap risk or merit.
- **FR-008**: Provenance other than `original` or `approved:<note>` MUST be refused (validation class), as the engine
  already requires; labels MUST be non-empty, at most 128 characters and unique.
- **FR-009**: The MCP tool `score.screen` MUST be read-only, take inline reference melodies and return the same report.
- **FR-010**: The GUI bundle export MUST write the report as `originality_screen.json`; other bundle callers are
  unchanged unless they opt in.
- **FR-011**: Outputs MUST name input files by last path component and sha256 only, never by directory; no output or
  evidence file contains a credential, key or provider data (the screen uses none).
- **FR-012**: The screen MUST run offline with zero outbound connections, 0 USD, and write nothing (CLI and MCP).
- **FR-013**: The report builder MUST live in the Qt-free core; the CLI and MCP routes MUST stay Qt-free (the
  Qt-free core build and `governance.qt_free_core` prove it).

### Key Entities

- **Screen report** (`midigenesis.originality_screen/1`): kind, statement, disclaimer, detector, threshold, outcome,
  max_overlap, sources, matches, song lines.
- **Reference source**: label, declared provenance, identity (file name and sha256, CLI only), screened lines.
- **References manifest** (`midigenesis.screen_references/1`): list of {label, provenance, file}.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of reports produced by the three named tests contain detector name, version, threshold value and
  status, and every source label with its provenance.
- **SC-002**: An identical reference and a +5 transposed reference each give outcome `hit` with overlap 1; an
  unrelated reference gives `clear`.
- **SC-003**: Every negative case in User Story 1 scenario 6 exits with its documented code and prints no report.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)"`
  lists 3 tests and all pass.
- **SC-005**: The registered MCP tool count grows by exactly one (`score.screen`) and the tool catalog matches.

## Assumptions

- The detector is the shipped MG-085 fingerprint screen, unchanged; its version label is `mg-085/1`.
- Overlap risk, merit and legal questions are out of scope; the screen only finds near-literal shared material.
- The GUI reference picker is not part of this feature (reversible lead decision); the GUI export reports
  `not_screened` until one exists.
