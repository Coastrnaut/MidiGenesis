# Feature Specification: Planted-transform suite

**Feature Branch**: `feat/mg-675-planted-transforms`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-675 (R6-018), preamble S1. Planted-transform suite. Why: theme T5 (Detector and validator calibration); enables the experiments of theme T5. Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: detectors can be scored against independent labels (G3). Acceptance scenarios: Each transform is deterministic per seed and its label file lists every planted occurrence. Failure that must be detectable: Labels disagree with the transformed notes. Any of these means not done."

**Ledger scope**: Deterministic transforms with ground-truth labels: transpose, re-rhythm, ornament, inner-voice placement, reharmonise, fragment, augment; each output records what was planted where. Acceptance: each transform is deterministic per seed and its label file lists every planted occurrence; `ctest --preset windows-msvc-release -R "^(core\.r6_transform_suite)"` passes. Predecessors MG-659 (R6-004 frozen fixture set and planted-transform seed list), MG-651, MG-652.

## Clarifications

### Session 2026-12-05

- Q: Are the labels independent of the detectors they will score? → A: Yes, from construction, never from the detector under test.
- Q: What transform sizes are planted? → A: The documented parameter grid frozen in E04 (7 transforms x 4 levels); this feature documents the grid in its contracts and E04 uses it unchanged.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plant a transformed motif occurrence with a ground-truth label (Priority: P1)

An experiment runner (E04 detector calibration, later E32, E43, E47, E51 and the fault set of R6-094) needs songs that contain a known developed occurrence of a motif of the same song, together with a label that says exactly which transform was planted, at what size, from which source passage, into which track, at which bar and beat, and which notes make it up. The runner takes one of the 24 frozen R6-004 songs, a transform name, a size level (1..4) and the seed from the frozen seed list, and gets back the transformed song plus its label document.

**Why this priority**: Without labels that come from construction, no detector can be scored independently of itself (G3); every theme-T5 experiment depends on it.

**Independent Test**: Plant every one of the 7 transforms at every level 1..4 into every one of the 24 frozen songs with the frozen seeds and check that each output has a label with one occurrence whose listed notes are exactly the notes of the output in the labelled window and track.

**Acceptance Scenarios**:

1. **Given** frozen song main-01, transform `transpose`, level 2 and the frozen seed of (main-01, transpose), **When** the suite plants it, **Then** the output song contains one planted occurrence whose notes are the source passage shifted by the level's interval, and the label names the transform, level, seed, source passage (track, bar, beat, notes) and the planted occurrence (track, bar, beat, section, notes).
2. **Given** any of the 24 songs, any of the 7 transforms (`transpose`, `re_rhythm`, `ornament`, `inner_voice`, `reharmonise`, `fragment`, `augment`) and any level 1..4, **When** the suite plants it, **Then** the label lists every planted occurrence and every other change it made to the song (notes removed under the planted window, chord symbols replaced, accompaniment notes moved), and nothing in the output differs from the input outside what the label lists.
3. **Given** a transform name that is not one of the seven or a level outside 1..4, **When** the suite is asked to plant it, **Then** it refuses with a named error (`transform.unknown`, `transform.bad_level`) and writes no output.
4. **Given** a song that has no inner voice (fewer than three pitched tracks) and transform `inner_voice`, or a song with no top-voice passage of at least three notes, **When** the suite is asked to plant it, **Then** it refuses with a named error (`transform.no_inner_voice`, `transform.no_source`) instead of planting somewhere else silently.

---

### User Story 2 - Deterministic, reproducible planted sets (Priority: P1)

A runner on another day, or on the evidence build, regenerates the planted set and must get the same bytes, so that results are reproducible and the labelled set can be pinned by hash.

**Why this priority**: The planted set is a frozen experimental input; a set that drifts makes results unreproducible.

**Independent Test**: Plant every (song, transform, level) twice and compare output songs and label documents byte for byte; compare the label documents with the committed golden label files.

**Acceptance Scenarios**:

1. **Given** the same song, transform, level and seed, **When** the suite plants twice, **Then** the output song and the label document are byte-identical.
2. **Given** the committed golden label files of the planted set (one per frozen song), **When** the test regenerates the set, **Then** each regenerated label document equals its committed copy byte for byte, including the recorded output song hash.
3. **Given** the same song and transform with two different seeds, **When** the suite plants both, **Then** the seed changes at least the choice of source passage or target place across the frozen set (the seed is used, not ignored).

---

### User Story 3 - Disagreement between label and notes is detected (Priority: P1)

A reviewer or a downstream feature (R6-094 fault set, R6-016 development detector tests) must be able to check that a label really describes the song it came with; a label that disagrees with the transformed notes must be caught, never trusted.

**Why this priority**: The failure named by the ledger: "Labels disagree with the transformed notes" must be detectable.

**Independent Test**: Run the label verifier on every planted output (no problem reported), then on deliberately corrupted labels and outputs (each corruption reported).

**Acceptance Scenarios**:

1. **Given** a planted output and its own label, **When** the verifier checks them, **Then** it reports no problem.
2. **Given** a label in which one planted note's pitch, start or track was changed, **When** the verifier checks it against the output, **Then** it reports a problem naming the occurrence.
3. **Given** an output in which a note outside the labelled changes was added or moved, **When** the verifier checks it against the input and the label, **Then** it reports an unlabelled change.
4. **Given** a label whose planted notes no longer stand in the declared transform relation to the source notes (for example a transposition label whose notes are not a constant shift of the source), **When** the verifier checks it, **Then** it reports a relation problem.

### Edge Cases

- A source passage with several simultaneous notes in the top voice: the motif is the highest note of each onset (one note per onset).
- A planted occurrence that would run past the end of the song: the target place is chosen only among places where the whole occurrence fits; if none exists the suite refuses with `transform.no_target`.
- Pitches leaving MIDI range 0..127 after transposition or octave placement: the target octave is chosen so every planted pitch stays in range, otherwise `transform.no_target`.
- Augmentation or re-rhythm making the occurrence longer than one bar: the label records the true end and every bar the occurrence spans.
- Drum and percussion tracks are never a source, target or accompaniment track.
- Locked tracks, notes or chords in the way: the place is skipped (FR-011).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The suite MUST offer exactly seven transforms with these stable names: `transpose`, `re_rhythm`, `ornament`, `inner_voice`, `reharmonise`, `fragment`, `augment`, each at size levels 1..4 taken from one documented, frozen parameter grid (the grid E04 uses: 24 songs x 7 transforms x 4 sizes); changing a grid value changes the generator version and the golden label files.
- **FR-002**: For each (song, transform, level, seed) the suite MUST take a source passage of the song's top voice and plant one transformed occurrence of it at another place of the song, and MUST return the output song and one label document.
- **FR-003**: The label document MUST record: label schema id and version, generator name and version, song id, input song hash, output song hash, transform, level, the level's parameters, seed, ticks per quarter, the source passage (track, 1-based bar and beat, tick span, notes) and every planted occurrence (type, track, 1-based bar and beat, tick span, bars spanned, section name, the planted notes with their role `motif` or `ornament`), plus every other change made (notes removed under the occurrence, chord symbols replaced, accompaniment notes moved).
- **FR-004**: Labels MUST come from construction only: the suite never calls a detector, metric or analysis whose result a label would later be scored against, and the output song carries no hint of the planting (planted notes have no motif id).
- **FR-005**: Planting MUST be deterministic: the same inputs give byte-identical output song and label; the seed MUST select the source passage and target place.
- **FR-006**: Invalid requests MUST be refused with a named error and no output: `transform.unknown`, `transform.bad_level`, `transform.no_source`, `transform.no_target`, `transform.no_inner_voice`.
- **FR-007**: A verifier MUST check a (input, output, label) triple and report every disagreement: a labelled note missing from the output, an unlabelled note in a labelled window, a change outside the labelled changes, a planted note set that does not stand in the declared transform relation to the source, and an output hash that does not match.
- **FR-008**: The planted set for the 24 frozen R6-004 songs x 7 transforms x 4 levels with the frozen seeds MUST be written as committed golden label files (one per song) by a test tool, and the test MUST regenerate the set and compare it byte for byte.
- **FR-009**: The label schema MUST be documented in the feature's contracts with every field, its unit and base (ticks, 1-based bar and beat), so later features (development detector, construct levels, fault set, lab plant command) reuse it unchanged.
- **FR-010**: The suite MUST work offline in the Qt-free core, with zero outbound connections and no provider call (0 USD).
- **FR-011**: Planting MUST respect locks: it never removes, moves or replaces a locked note or chord and never plants into a locked track; places that would need it are skipped (no place left: `transform.no_target`).
- **FR-012**: Labels, golden files and evidence MUST contain only musical data, song ids, hashes and repository-relative paths: no credentials, no personal data, no user home paths.
- **FR-013**: This feature adds no CLI command, MCP tool or exit code; refusals are library error codes. The studio surface (`studio lab plant`, R6-061 exit-code table) is added by MG-720 on top of this library.

### Key Entities

- **Transform request**: song (and its id), transform name, level 1..4, seed.
- **Source passage**: top-voice notes of a window of 1 bar (else 2, else 4 bars, the first width at which any window qualifies) chosen by the seed.
- **Planted occurrence**: the transformed copy of the source passage, its track, place, span, section and notes.
- **Label document**: the record of one planting (FR-003), schema `midigenesis.r6.planted_labels.v1`.
- **Planted set**: all label documents of one frozen song (28 plantings), schema `midigenesis.r6.planted_set.v1`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 672 of 672 plantings (24 songs x 7 transforms x 4 levels) succeed with the frozen seeds, or any refusal is a named error listed in the golden file; each successful label lists exactly one planted occurrence whose notes match the output (verifier reports 0 problems).
- **SC-002**: 672 of 672 plantings are byte-identical on a second run, and all 24 golden label files match a regeneration byte for byte.
- **SC-003**: Each of the four corruption kinds of User Story 3 is reported by the verifier on 100% of the corrupted cases the test makes.
- **SC-004**: The two unknown-request kinds and the three no-place kinds are each refused with their named error in the test.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(core\.r6_transform_suite)"` reports 1 test and it passes; it also passes in the Qt-free core build.

## Assumptions

- E04 refusal handling (lead decision 2026-12-05, recorded before any E04 run, reversible): refused plantings carry `status: refused` and their diagnostic in the planted set; the E04 primary excludes them from per-song recall (no positive exists) and lists them by song; the sensitivity analysis counts them as misses (denominator 672). Details in contracts/planted-labels.md.

- The input songs are the 24 frozen R6-004 MGL songs compiled with the fixture compile seed 20261203; the per-(song, transform) seeds come from the frozen seed list `tests/fixtures/r6/main/planted-transform-seeds.json` and all four levels of one (song, transform) share that seed.
- One planted occurrence per output; the label keeps a list of occurrences so later features can plant more (for example motif recurrence counts).
- The top voice is the track with role Lead, else the pitched track with the highest mean pitch; an inner voice is a pitched track that is neither the top voice nor the bass voice (the pitched track with the lowest mean pitch).
- Exposing the suite on the studio CLI (`studio lab plant`) belongs to MG-720 and is out of scope here.
- Labels are ground truth by construction; they describe what was planted, not how a listener hears it (no listening claim).
