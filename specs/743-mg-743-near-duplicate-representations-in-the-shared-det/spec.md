# Feature Specification: Near-duplicate representations in the shared detector library

**Feature Branch**: `feat/mg-695-743-album-dedup-lab` (group branch; feature MG-743, research id R6-219)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-743 (R6-219) Near-duplicate representations in the shared detector library. Why: theme T19
(Long-form and album coherence instruments); informs paper reasons C19-R2, C18-R4 (moves no claim reason). Who: people
and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: near-duplicate representations
exist once, in the shared library, so every guard and screen measures the same thing. Basis: Broder 1997,
doi:10.1109/SEQUEN.1997.666900 (resemblance and containment); Janssen, van Kranenburg and Volk 2015,
doi:10.5281/zenodo.1418357. Acceptance: R6-018 planted transposed, re-rhythmed and re-voiced copies reach resemblance 1.0
in the representation that is invariant to that transform and below 1.0 in the others; a transplanted section's
containment equals its share of the host song within one n-gram; outputs are byte-identical on rerun; existing
diversity results are unchanged (golden test). Failure that must be detectable: a planted copy is not at resemblance 1.0
in its invariant representation, or containment of a transplanted section is wrong."

## Context

Several Round 6 instruments need to say "this passage is (nearly) the same as that one": the album motif map (MG-703),
the selection distance, the album duplicate guard (MG-746) and the album duplication screen (MG-695). If each of them
kept its own n-gram code, two guards could disagree about the same pair of songs and no experiment could say which one
measured what. This feature puts three near-duplicate representations into the one shared detector library, next to
the all-voices fingerprints of MG-687 (R6-019), each with exact set resemblance and containment (Broder 1997), so
every consumer queries the same functions. A representation is a measurement, never a judgement of originality,
overlap risk or merit.

## Clarifications

### Session 2026-12-06

- Q: Why a separate feature? → A: Representations are reused by several consumers; the album guard adds only masking,
  threshold and the report.
- Q: Exact or estimated Jaccard? → A: Exact set Jaccard and containment (songs and albums are small); no sketching.
- Q: Default n? → A: Interval and contour n = 6 as the existing top-line screen, onset shingles of 2 bars; frozen
  before E32.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A planted copy is found by the representation that ignores its change (Priority: P1)

An experiment runner (E04, E32) plants a transformed copy of a passage into a song with the R6-018 planted-transform
suite and asks the library how similar the copy is to its source in each representation. The representation that is
invariant to the transform reports resemblance 1.0; a representation that is sensitive to the transform reports less,
so a reader can tell which kind of change was made.

**Why this priority**: it is the core promise of the feature and the failure line of the prompt.

**Independent Test**: `core.r6_simrepr_invariance` plants transposed, re-rhythmed, re-voiced and augmented copies into
the frozen R6-004 songs and checks the invariance table below.

**Acceptance Scenarios**:

1. **Given** a song from the frozen R6-004 set and an R6-018 planting of transform `transpose` (any level), **When** the
   source passage and the planted occurrence are compared in every representation, **Then** `interval`, `contour` and
   `onset` all report resemblance 1.0.
2. **Given** an R6-018 planting of transform `re_rhythm` at level 4 (every inter-onset interval changed), **When** source
   and occurrence are compared, **Then** `contour` reports resemblance 1.0 and `interval` and `onset` report resemblance
   below 1.0.
3. **Given** an R6-018 planting of transform `inner_voice` (the copy re-voiced an octave away into a middle track),
   **When** source and occurrence are compared, **Then** `interval`, `contour` and `onset` report resemblance 1.0, and
   **When** the source is compared with the host track's window, **Then** the all-voices `interval` containment of the
   source in that window is 1.0; the containment in the top-voice-only extraction (the skyline the pre-existing screens
   use) is reported for contrast and not asserted, because R6-018 moves the copy into a middle track where it is often
   that track's own top line.
4. **Given** an R6-018 planting of transform `augment`, **When** source and occurrence are compared, **Then** `interval`
   and `contour` report resemblance 1.0 and `onset` reports resemblance below 1.0.
5. **Given** two passages of which one is too short to form a single n-gram (or shingle), **When** they are compared,
   **Then** the comparison is reported as `known: false` with resemblance and containment absent, never as 0 or 1.

---

### User Story 2 - A transplanted section is measured by containment (Priority: P1)

A guard needs to know that a section copied from song B into a longer song A is present in A, even though A as a whole
is mostly different. Resemblance of the section and the host is small; containment of the section in the host is 1.0,
and the containment of the host in the section equals the section's share of the host.

**Why this priority**: it is the second failure line of the prompt and what the album duplicate guard relies on.

**Independent Test**: `core.r6_simrepr_containment` builds hosts with a transplanted section of known size.

**Acceptance Scenarios**:

1. **Given** a host song made of original material with a section of another song transplanted into it at a bar line,
   **When** the section is compared with the host in the `interval` and in the `contour` representation, **Then** the containment of the section in the
   host is 1.0 in both; in `interval`, where the original host material has distinct n-grams (set size equals window
   count), the containment of the host in the section equals the section's share of the host (the n-gram windows lying
   wholly inside the section divided by all n-gram windows of the host) within one n-gram (1 divided by the host's
   n-gram count); in `contour`, whose three-symbol n-grams repeat inside a host so that a set ratio cannot equal a
   window share, the containment of the host in the section is below 1.0.
2. **Given** the same host, **When** the comparison is restricted to the transplanted section's time span of the host
   (section level), **Then** resemblance with the source section is 1.0 in all three representations (onset shingles
   of the whole host are not used for the containment rule of Scenario 1: a shingle that starts in the section and
   reaches past it also holds host onsets, so whole-host onset containment is reported but not required to be 1.0).
3. **Given** a host that does not contain the section, **When** they are compared, **Then** the containment of the
   section in the host is below 1.0.

---

### User Story 3 - Results are stable, named and leave existing results alone (Priority: P2)

Every result names its representation, its n (or shingle width) and the library version, so a record written today can
be read next round. Running the same comparison twice gives the same bytes, and adding these representations changes
no existing similarity, diversity or originality result.

**Why this priority**: reproducibility is required for every experiment that consumes the results.

**Independent Test**: `core.r6_simrepr_deterministic`.

**Acceptance Scenarios**:

1. **Given** the frozen R6-004 songs, **When** the representation report of every song and every pairwise comparison
   of a fixed subset is produced twice in one process and once more in a new process, **Then** the JSON bytes are
   identical and equal to the committed golden file.
2. **Given** the committed golden of the existing batch diversity report (MG-270, top and all voices) on fixed songs,
   **When** the report is produced after this feature, **Then** it is byte-identical to the golden.
3. **Given** any result, **When** it is printed, **Then** it names `representation`, `n`, `unit` and `version`
   (`mg-743/1`).
4. **Given** a comparison request of two sets of different representations or different n, **When** it is made,
   **Then** it is refused with diagnostic `simrepr.mismatch` and no value.

### Edge Cases

- Drum and percussion tracks are never represented (no pitch line); a song with only drums has empty sets and every
  comparison with it is `known: false`.
- Zero-duration notes are ignored, as in the all-voices extraction of MG-687.
- Identical voice lines inside a track count once (MG-687 rule); n-grams are sets, so a repeated pattern counts once.
- A section span that contains fewer notes than one n-gram needs yields an empty set (`known: false`).
- Onset shingles near the end of a span are cut at the span end, for both sides alike.
- Meter changes: the 2-bar shingle width is taken from the meter at the shingle's first onset.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared detector library MUST offer three near-duplicate representations of a song, a track or a time
  span of either, built on the all-voices line extraction of MG-687 (every voice line of every pitched track):
  `interval` (n-grams of consecutive steps, each step the pitch interval clamped to plus or minus 12 semitones and the
  inter-onset-ratio class; transposition- and tempo-invariant), `contour` (n-grams of consecutive pitch directions up,
  down or same; transposition- and rhythm-invariant) and `onset` (shingles of the onset pattern of all notes in the
  2 bars that start at each onset, pitch-free; transposition- and voicing-invariant).
- **FR-002**: Defaults are frozen before experiment E32: `interval` n = 6, `contour` n = 6, `onset` width 2 bars. A
  caller may choose another n (2..16) or width (1..8 bars); the chosen value is named in every result.
- **FR-003**: For any two sets of the same representation and n the library MUST report exact (never sketched or
  estimated) set resemblance
  |A ∩ B| / |A ∪ B| and both containments |A ∩ B| / |A| and |A ∩ B| / |B|, plus the three set sizes; no estimation or
  sketching.
- **FR-004**: Comparisons with an empty set MUST be reported as `known: false` without values.
- **FR-005**: Comparing sets of different representations or n MUST be refused with `simrepr.mismatch`.
- **FR-006**: Representations MUST be available at whole-song, whole-track and section (time span) level; a span is a
  half-open tick range and only notes whose onset lies inside it count.
- **FR-007**: Every result MUST name `representation`, `n`, `unit` (`steps` or `bars`) and `version` (`mg-743/1`).
- **FR-008**: Results MUST be deterministic: the same input gives byte-identical JSON in every run and process.
- **FR-009**: The pre-existing similarity, diversity and originality results (MG-085 screen, MG-270 batch diversity,
  MG-669 screen report, MG-687 fingerprints) MUST stay byte-identical; a golden test pins the MG-270 batch diversity
  report.
- **FR-010**: The representations are computed offline from the score alone: zero outbound connections, no provider,
  0 USD, no file access, and the library stays in the Qt-free core.
- **FR-011**: The R6-018 invariance table (User Story 1) and the containment rule (User Story 2) are checked by the
  named tests on the frozen R6-004 songs and the R6-018 seed list.
- **FR-012**: Evidence is the ctest logs of the three named tests, recorded under `.autonomy/evidence/MG-743/` with
  command, exit code, log sha256 and revision; evidence and goldens hold only set sizes and ratios of the frozen
  original fixtures (no credentials, no provider data, no personal paths).
- **FR-013**: Failures are library diagnostics only (`simrepr.bad_n`, `simrepr.bad_track`, `simrepr.bad_span`,
  `simrepr.mismatch`); this feature adds no CLI command and no exit code.

### Key Entities

- **Representation set**: representation name, n (steps or bars), unit, version, the set of distinct n-grams or
  shingles and the number of windows that produced them.
- **Set comparison**: the two set sizes, the shared size, resemblance, both containments, `known`, and the naming
  fields of FR-007.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the checked R6-018 plantings meet the invariance table: resemblance exactly 1.0 in each invariant
  representation and below 1.0 where the table says so, with at least 10 known comparisons per transform and
  representation so that the check cannot pass vacuously; interval and contour are compared at n 6 and at n 3 (the
  labelled motifs have 4-8 notes), onset at its default 2 bars (`core.r6_simrepr_invariance`).
- **SC-002**: For every constructed transplant host, the containment of the section in the host is 1.0 (interval and
  contour) and, in `interval`, the containment of the host in the section differs from the section's share by at most
  one n-gram (contour: below 1.0)
  (`core.r6_simrepr_containment`).
- **SC-003**: Two runs and a fresh process give byte-identical reports equal to the committed golden, and the MG-270
  golden is unchanged (`core.r6_simrepr_deterministic`).
- **SC-004**: The three named tests pass in the Release and the Qt-free core builds.

## Assumptions

- "Re-voiced copy" is the R6-018 `inner_voice` transform; the representation that is not invariant to re-voicing is
  the top-voice-only extraction the pre-existing screens use, which is reported for contrast and not asserted
  (Scenario 1.3).
- The invariance table compares the source passage and the planted occurrence as labelled by R6-018 (label notes);
  the inner-voice contrast is measured in the host track's window of the output song.
- The originality screen (MG-669) keeps its current detector; calling these representations from it is optional and
  not part of this feature.
- Consumers (MG-695, MG-703, MG-746) adopt these functions in their own features.
- The test fixtures are the frozen R6-004 songs and the R6-018 seed list; no music is copied from outside.

## Dependencies

- MG-687 (R6-019) all-voices line extraction; MG-675 (R6-018) planted-transform suite; MG-651, MG-652 (R6 fixtures and
  harness).
