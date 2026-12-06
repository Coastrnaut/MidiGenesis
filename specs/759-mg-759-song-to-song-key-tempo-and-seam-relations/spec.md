# Feature Specification: Song-to-song key, tempo and seam relations

**Feature Branch**: `feat/mg-739-760-diag-boundary`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-759 (R6-100), preamble S1. Song-to-song key, tempo and seam relations. Why: theme T19 (Long-form and album coherence instruments); informs paper reasons C18-R3, C17-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: song-to-song relations become declared, realised-checked album fields rather than an implicit template (C18-R3), and album seams become measurable like section seams (C17-R3). Basis: Krumhansl and Kessler 1982, doi:10.1037/0033-295X.89.4.334 (key distance); Kell and Tzanetakis 2013, doi:10.5281/zenodo.1415653 (key and tempo in track ordering); Bittner et al. 2017, doi:10.5281/zenodo.1417027 (playlist sequencing and transitions). Acceptance scenarios: Planted relation violations (wrong key relation, tempo jump outside band, register leap at a seam) are reported on the right pair and field; a plan with `free` everywhere reports measurements without pass/fail. Failure that must be detectable: A planted relation violation is not reported on its pair, or a check reads the declared key instead of the notes."

**Ledger scope**: An album relation plan (schema mg.album.relations/1, stored beside the bible): for each adjacent pair a key relation (same, relative, dominant or subdominant, step, free), a tempo relation (ratio band, half or double time, free) and seam bands; checks use the realised key from the notes (not the declared field) and realised tempo; song-to-song seam metrics compare the last bars of song i with the first bars of song i+1 (key distance on the circle of fifths and a profile distance, tempo ratio, density step, register jump, final cadence) reusing the R6-014 seam metrics at album scale; exposed as `midigenesis_ws studio album relations --json`. Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_album_relations|core\.r6_album_seams|cli\.r6_album_relations)"` passes. Predecessors MG-646, MG-668, MG-756, MG-695, MG-662, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: What relation plan applies when none is declared? → A: All relations `free` (measure only); the person or the album loop declares relations (FR-002).
- Q: Which bars form a song-to-song seam window? → A: Last 4 bars and first 4 bars; documented and frozen before E31 (FR-005).
- Q: What metric status do the album seam metrics get? → A: All album seam metrics recorded as `unchecked` diagnostics in R6-006 (FR-008).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Declared song-to-song relations are checked against the music (Priority: P1)

A person or the album loop declares, for each adjacent pair of album tracks, how the second song relates to the first in key and tempo. The check reads the key each song actually plays (estimated from its notes) and its realised tempo, and reports each pair and field as pass or fail with the measured value.

**Why this priority**: C18-R3 needs album relations that are declared and checked, not assumed from a template.

**Independent Test**: `core.r6_album_relations`.

**Acceptance Scenarios**:

1. **Given** an album of R6-004 songs with a relation plan whose declared relations hold, **When** the relations are checked, **Then** every declared pair field reports `pass` with its measured value.
2. **Given** a planted wrong key relation on pair 2-3 (declared `dominant`, realised a tritone apart), **When** checked, **Then** pair 2-3 field `key` reports `fail` and no other pair or field fails.
3. **Given** a planted tempo jump outside the declared ratio band on pair 1-2, **When** checked, **Then** pair 1-2 field `tempo` reports `fail` with the measured ratio.
4. **Given** a song whose declared key field differs from the key its notes play (negative case), **When** checked, **Then** the check uses the key from the notes and the result follows the realised key.
5. **Given** a plan with `free` for every relation and band, **When** checked, **Then** every pair reports its measurements with outcome `measured` and no pass/fail.
6. **Given** an invalid plan (unknown relation name, a pair count that does not match the album, a band with min > max), **When** it is validated, **Then** it is refused with a named album diagnostic and nothing is checked.
7. **Given** no stored relation plan, **When** checked, **Then** the default plan (all `free`) is used and stated in the output.

---

### User Story 2 - Song-to-song seams are measurable like section seams (Priority: P1)

An experiment runner measures each seam between consecutive songs: the last 4 bars of song i against the first 4 bars of song i+1, with the same metric definitions as the section seams (pitch jump, density step, harmonic continuity, closing long note, closing tonic, cadence at the boundary) plus key distance (circle of fifths and a key-profile distance) and tempo ratio. Declared seam bands turn a measurement into pass or fail.

**Why this priority**: C17-R3 asks that album seams be measurable with the same instruments as section seams.

**Independent Test**: `core.r6_album_seams`.

**Acceptance Scenarios**:

1. **Given** two songs, **When** their seam is measured, **Then** the result lists every seam metric with its value computed on the 4-bar windows, and the values equal the section-seam metric computed on a composition made of the two windows.
2. **Given** a planted register leap at seam 3-4 and a declared register band, **When** measured, **Then** seam 3-4 field `pitch_jump` (the frozen `seam.pitch_jump` definition, which measures the register jump) reports `fail` and the other seams do not.
3. **Given** a song shorter than 4 bars, **When** measured, **Then** the window is the whole song and the result says so.
4. **Given** the same album twice, **When** measured, **Then** the JSON is byte-identical.
5. **Given** a seam metric that cannot be computed (an empty window, no pitched notes), **When** measured, **Then** it is reported `not_measured` with a reason, never as a pass.

---

### User Story 3 - One studio command reports relations and seams (Priority: P2)

A person or agent runs `midigenesis_ws studio album relations --json` and gets the relation and seam report of the workspace album in the studio envelope.

**Why this priority**: experiments drive the album through the studio CLI only.

**Independent Test**: `cli.r6_album_relations`.

**Acceptance Scenarios**:

1. **Given** a workspace album with three tracks and a stored relation plan, **When** the command runs, **Then** it exits 0 and the JSON holds per pair the key and tempo results and per seam the metric results; the verdict is in `outcome` (`pass`, `fail` or `measured`).
2. **Given** `--plan FILE` with an invalid plan (negative case), **When** the command runs, **Then** it exits with the validation code of the studio exit table and names the diagnostic.
3. **Given** an album with fewer than two produced tracks, **When** the command runs, **Then** outcome is `not_applicable` with the reason.

### Edge Cases

- A track without music (no branch) breaks its two pairs: they are `not_measured` with the reason; other pairs are checked.
- A song in a mode other than major or minor: key relations use the estimated key's tonic and mode; `relative` means relative major/minor; other modes compare by tonic only.
- Tempo relation `half or double time` passes when the ratio is within the band around 0.5 or 2.
- A tempo map with changes: the realised tempo is the tempo at the end (song i) and at the start (song i+1).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album MUST be able to store a relation plan (schema `mg.album.relations/1`) beside its bible: per adjacent pair a key relation (`same`, `relative`, `dominant`, `subdominant`, `step`, `free`), a tempo relation (ratio band [min, max], `half_double`, `free`) and optional seam bands per seam metric.
- **FR-002**: The default plan is all `free` (measure only).
- **FR-003**: Key relation checks MUST use the key estimated from the notes only (notes evidence), never the declared key field; tempo checks use the realised tempo at the seam.
- **FR-004**: Each check result MUST name the pair (1-based positions and track ids), the field, the declared relation or band, the measured value and the outcome (`pass`, `fail`, `measured`, `not_measured` with reason).
- **FR-005**: Song-to-song seam metrics MUST compare the last 4 bars of song i with the first 4 bars of song i+1 using the frozen section-seam definitions, plus key distance (circle-of-fifths steps and a key-profile distance) and tempo ratio; the 4-bar window is frozen before E31.
- **FR-006**: An invalid plan MUST be refused with a named album diagnostic; nothing is checked.
- **FR-007**: `midigenesis_ws studio album relations --json [--plan FILE]` reports the relations and seams, verdict in `outcome`, using the existing studio exit classes (no new exit code).
- **FR-008**: All album seam metrics are recorded as `unchecked` diagnostics with R6-006 metric cards, in an album-scope registry beside the per-song metric registry (album seams describe a pair of songs, not one song, so the per-song registry counts and goldens stay unchanged; reversible decision, plan §Design 7).
- **FR-009**: Output is deterministic (byte-identical for the same album and plan).
- **FR-010**: Offline only, zero outbound connections, 0 USD; the analysis stays in the Qt-free core.

### Key Entities

- **Relation plan**: schema, pairs [{key, tempo, seams: {metric: [min, max]}}], one per adjacent pair.
- **Pair result**: positions, track ids, field, declared, measured, outcome.
- **Seam result**: positions, windows (bars), metric values, band outcomes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted relation violations are reported on the right pair and field, with 0 failures elsewhere.
- **SC-002**: A plan with `free` everywhere yields 0 pass/fail outcomes and every measurement present.
- **SC-003**: Album seam values equal the section-seam values on the joined windows in 100% of fixture seams.
- **SC-004**: Two runs give byte-identical JSON.
- **SC-005**: 0 checks read the declared key field (a planted declared/realised mismatch follows the notes).

## Assumptions

- MG-756 (section seam metrics) and MG-695 (album checks, order profiles) are on main before implementation; the seam definitions are reused, not redefined.
- The key-profile distance is the correlation distance between the Krumhansl-Kessler profiles of the two estimated keys (1 - r).
- `step` means tonics a major or minor second apart, mode free.
