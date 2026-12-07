# Feature Specification: Located checkers on theory definitions version 2 (V5-V8, V11, V13)

**Feature Branch**: `feat/mg-877-890-checkers-v2` (spec directory `specs/877-mg-877-located-checkers-on-theory-definitions-version-2`)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-877 Located checkers on theory definitions version 2 (V5-V8, V11, V13): implement
theory-definitions-v2.md V5, V6, V7, V8, V11, V13 in the MG-742 located voice-leading checkers and (V13) the MG-753
cadence checker behind the definitions version, version 1 byte-identical."

## Context

- Theory definitions version 2 (`docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md`, sha256
  202eeebd..., frozen by MG-874; amendment A1 by MG-882) is a delta on the frozen version 1 definitions (sha256
  c89e75d8...). Its change log marks six changes "implementation pending": C5 (V5 held or prepared tendency tones), C6
  (V6 time-based crossing persistence), C7 (V7 pop texture: `sep/1` voice separation and pop scope), C8 (V8 ornamented
  tendency tones), C11 (V11 new rule `vl.dim_to_perfect_fifth`) and C13 (V13 `pre/1` preprocessing of performed MIDI).
- The MG-874 dispositions (`docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md`) leave seven rows with
  "checker implementation pending: MG-877": MG-725 #3, #4, #5, #10, #18, MG-742 M4 and MG-742 P-RD1.
- The product located checkers are the MG-742 voice-leading checkers (definitions reading, eight `vl.*` rules) and the
  MG-753 cadence checker (`cad.type`, realised-notes and chord-map modes). Both implement version 1 only.
- The MG-728 reference checkers already implement version 2 (reference version 2, MG-875, with its change log and the
  reading decisions RD-V2-1..7 in `contracts/theory-reference-protocol.md`). The reference is the black-box oracle of the
  product tests; product sources never name or read it (independence rule B5 of MG-742).
- Seam contract (MG-756, `tests/r6/seams/seam_contract_frozen.cmake`): the MG-753 cadence checker sources
  (`src/theory/checkers_harmony.cpp`, `include/midigenesis/theory/checkers_harmony.h`) are in the frozen code map. A
  change to them needs an owner-approved seam deviation. This feature changes neither file (see FR-012); the MG-742
  voice-leading checker sources are not in the code map.
- Predecessors (all pass): MG-742, MG-753, MG-874, MG-875, MG-651, MG-652; MG-885 (version 2 quantisation guard and
  the `pre/1` onset snap helper) is merged on this branch and gated with it.
- E51 (MG-808) measures checker precision; its version 2 secondary needs this feature, which must land before the MG-769
  evidence-build freeze.

## Clarifications

### Session 2026-12-06

Autonomous run: each question resolved with the recommended default (reversible lead decisions).

- Q: How does the checker know a passage is pop and which voices are the melody and C1? → A: From the passage texture
  `pop` (fixture label or caller); the melody is the first voice in role order and C1 the second, taken before `sep/1`
  (a separated line belongs to its source voice).
- Q: What scope and kind do version 2 pop findings carry in their evidence? → A: Findings set to severity `info` by V7
  carry `scope: "convention"`, `kind: "observation"`; every other version 2 finding is `sourced` / `verdict`; version 2
  crossing evidence carries `reading_d1: "v6_onsets_or_beat"` and `persistence_ticks`.
- Q: Which findings become diagnostics after `pre/1`? → A: A finding whose tick is the onset of a note still off the
  grid in one of the finding's source voices; the report also lists each such note as `{tick, voices, reason:
  "off_grid"}` under diagnostics.
- Q: Does the MG-742 input-scope check (FR-016) still apply under version 2? → A: Yes for score input (meter, PPQ,
  40-tick grid, short gaps give `input_out_of_scope` as in version 1); for performed input with `pre/1` the grid and
  short-gap causes are replaced by `pre/1` and its diagnostics, meter and PPQ still apply.
- Q: What does the version 2 cadence entry point do for score input? → A: It runs the unchanged MG-753 checker with the
  MG-885 version 2 quantisation guard and adds `definitions_version: 2`; for performed input with `pre/1` it applies
  `pre/1` to a copy of every pitched track first and adds `preprocessing: "pre/1"`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Version 2 rules on the voice-leading checkers (Priority: P1)

A researcher (E51, a studio analysis consumer) asks the located voice-leading checker for the version 2 reading of a
passage. The checker reports findings by the version 2 text: held or prepared tendency tones (V5), crossing that lasts a
beat (V6), ornamented resolutions (V8) and diminished-to-perfect fifths in similar motion (V11), each finding carrying the
version 2 definitions hash.

**Why this priority**: it closes five of the seven pending disposition rows and is what E51's version 2 secondary measures.

**Independent Test**: run the checker with version 2 on the version 2 fixtures `lt.tied_into_i`,
`sv.prepared_unresolved`, `sv.prepared_resolved`, `vc.crossed_whole`, `vc.crossed_restruck`, `hn.lt_retardation`,
`hn.seventh_suspended`, `lt.passing_away`, `cd.pac_appoggiatura_nct`, `dp.similar`, `hn.dp_contrary` and compare with
their labels.

**Acceptance Scenarios**:

1. **Given** `lt.tied_into_i` (B4 held from iii through V, then G4 over I), **When** checked with version 2, **Then** one
   `vl.unresolved_leading_tone` finding is reported on S at tick 0 (the held note's onset), severity warning.
2. **Given** `sv.prepared_unresolved` and `sv.prepared_resolved`, **When** checked with version 2, **Then** the first has
   one `vl.unresolved_seventh` finding at the prepared note's onset and the second has none.
3. **Given** `vc.crossed_whole` (one crossed whole note) and `vc.crossed_restruck` (four re-struck crossed quarters),
   **When** checked with version 2, **Then** each has one `vl.voice_crossing` finding with the same matching key and
   evidence `persistence_ticks` 1920.
4. **Given** `hn.lt_retardation`, `hn.seventh_suspended` and `cd.pac_appoggiatura_nct`, **When** checked with version 2,
   **Then** no tendency-tone finding is reported; **Given** `lt.passing_away`, **Then** one `vl.unresolved_leading_tone`
   finding at the B4 onset.
5. **Given** `dp.similar` (F5/B4 to G5/C5), **When** checked with version 2, **Then** one `vl.dim_to_perfect_fifth`
   finding at the second tick on the pair (upper, lower); **Given** `hn.dp_contrary`, **Then** none.
6. **Given** any passage, **When** checked with version 1 (the default), **Then** the report is byte-identical to the
   report before this feature.

---

### User Story 2 - Pop textures: voice separation and pop scope (Priority: P1)

A researcher checks a pop passage or a song whose pad track plays chords (overlapping notes in one track). With version 2
the checker separates the track into lines by `sep/1` instead of refusing it, marks each finding on a separated line
with `separation: "sep/1"`, and reports spacing, crossing and leading-tone findings on the melody and the melody-C1 pair
at severity `info`, apart from the chorale verdicts.

**Why this priority**: closes MG-725 #10; songs with chord pads are otherwise refused as not monophonic.

**Independent Test**: `pf.crossed_pop` with version 2, plus a constructed passage whose pad voice overlaps itself.

**Acceptance Scenarios**:

1. **Given** `pf.crossed_pop`, **When** checked with version 2, **Then** one `vl.parallel_fifths` finding on C1-C2 at
   tick 960 and no `vl.voice_crossing` finding.
2. **Given** a passage whose pad voice holds a chord (overlapping notes), **When** checked with version 1, **Then** it is
   refused `theory.voice_not_monophonic` (unchanged); **When** checked with version 2, **Then** the voice is split into
   lines ranked by pitch (highest first), named `<voice>.<k>`, placed where the voice was in role order, and every
   finding on such a line has evidence `separation: "sep/1"`.
3. **Given** a pop passage with spacing, crossing or leading-tone findings on M or on M-C1, **When** checked with version
   2, **Then** those findings have severity `info`; the same rules on C1-C3 pairs have severity `warning`.

---

### User Story 3 - Performed MIDI needs declared preprocessing (Priority: P2)

A caller checks performed (humanised) MIDI. With version 2 the caller declares the preprocessing step `pre/1`; the
checker snaps onsets and ends to the PPQ/4 or PPQ/6 grid within PPQ/16, bridges rests shorter than PPQ/4, records
`preprocessing: "pre/1"` in the report and reports findings that touch input still off the grid as diagnostics, not
verdicts. A performed input without a declared preprocessing step is refused with an error that names the input.

**Why this priority**: closes MG-725 #3 (V13); it is a guard rather than a new verdict.

**Independent Test**: a constructed passage with onsets 10-25 ticks off the grid and short rests, checked as performed
with and without `pre/1`, for the voice-leading checker and the cadence checker.

**Acceptance Scenarios**:

1. **Given** a performed passage, **When** checked with version 2 and no declared preprocessing, **Then** the voice
   checker and the cadence checker refuse it with `theory.preprocessing_missing`, naming the passage (or song title).
2. **Given** the same passage with `pre/1` declared, **When** checked with version 2, **Then** the report records
   `preprocessing: "pre/1"`, notes within 30 ticks of the grid are moved to it, and findings at notes still off the grid
   are listed under diagnostics.
3. **Given** a performed declaration with version 1, **When** checked, **Then** the request is refused as invalid
   options (version 1 has no preprocessing step).

---

### User Story 4 - Disposition rows closed (Priority: P2)

The engineering lead reads the MG-725 dispositions table and finds each of the seven MG-877 rows with a fixed disposition
citing the product file and the test.

**Independent Test**: grep the seven rows; each names MG-877 and "fixed".

**Acceptance Scenarios**:

1. **Given** the dispositions table after this feature, **When** a reviewer reads the rows MG-725 #3, #4, #5, #10, #18,
   MG-742 M4 and MG-742 P-RD1, **Then** each says fixed, names MG-877, the product file and `core.r6_theory_v2_checkers`.

### Edge Cases

- A tendency tone held over tc whose onset lies before the ending span: the finding is located at that onset (V5).
- The voice rests at tc - 1: no tendency note, no finding (V5; TD 9 step 2).
- Two notes between the tendency tone and its resolution, or one chord-tone note between: finding (V8 item 1).
- A crossing run with one inverted onset lasting less than a beat: no finding (V6); lasting exactly 480 ticks: finding.
- Pair stops being inverted because one voice stops sounding: persistence ends there (V6).
- `sep/1` on a track with no overlaps: unchanged (no `separation` mark).
- Equal pitches sounding together in one track: rank by pitch then by note order (as the reference reads it).
- `pre/1` turns a note into zero length: the note keeps the minimum grid length (PPQ/4 when its start is on the PPQ/4
  grid, else PPQ/6), as the reference reads V13.
- A resolving note exactly at tc + 480 resolves (closed window); a crossing lasting exactly 480 ticks is a finding.
- Rule subset requested with `vl.dim_to_perfect_fifth` under version 1: refused as unknown rule id.
- Input-scope check of MG-742 (FR-016: meter, PPQ, 40-tick grid, short gaps): unchanged for version 2 score input; for
  performed input with `pre/1`, the grid and short-gap causes are replaced by `pre/1` diagnostics (meter and PPQ still
  apply).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The voice-leading checker MUST accept a definitions version (1 or 2; default 1); any other value is refused
  `theory.notes_invalid`. Version 1 output MUST be byte-identical to the output before this feature for every existing
  input (fixtures, songs, CLI): the default and an explicit version 1 give the same bytes, and version 1 reports carry
  no version 2 field.
- **FR-002 (V5)**: Under version 2, the note checked at a change of function tc MUST be the voice's note sounding at
  tc - 1 when it has the tendency pitch class, whatever its onset; the finding is located at that note's onset.
- **FR-003 (V8)**: Under version 2, a leading tone (seventh) resolves when the voice reaches a resolution pitch by an
  onset in [tc, tc + 480] (closed window) with at most one note between, and that note a non-chord tone of the span
  sounding at its onset (the notes between are the voice's notes with onset after n's onset whose pitch differs from n's
  pitch, up to the resolving note; a re-strike of n's pitch is not a note between); when the note at tc - 1 is not the tendency tone, the voice's last tendency-pitch-class onset in [ta, tc) is
  checked (item 2); the inner-voice exception and the rest rule (TD 9 steps 2 and 4) are unchanged.
- **FR-004 (V6)**: Under version 2, a maximal inverted run of an adjacent pair MUST be a `vl.voice_crossing` finding
  when it has at least two inverted onsets or the pair stays inverted at least one beat (480 ticks at PPQ 480, the
  boundary value included) from the run's first inverted onset to the first later onset or note end of either voice at
  which the pair is not inverted or either voice is silent (amendment A1.1 reading); the evidence MUST add `persistence_ticks`.
- **FR-005 (V11)**: Under version 2 the checker MUST report rule `vl.dim_to_perfect_fifth` for every voice pair at each
  pair transition in similar motion from interval class 6 to 7: location t2, voices (upper, lower), severity warning,
  evidence from/to pitches and ticks, the two intervals, motion. Rests break transitions.
- **FR-006 (V7 separation)**: Under version 2 a voice with overlapping notes MUST be separated by `sep/1` before any rule
  runs (each note's line is its rank by pitch, highest first, among the voice's notes sounding at its onset, equal
  pitches in note order; line k is named `<voice>.<k>`, placed in the voice's role position; inside a line a note ends
  where the line's next note begins); findings on a separated line MUST carry evidence `separation: "sep/1"`. Version 1 keeps the refusal.
- **FR-007 (V7 pop scope)**: Under version 2 on a pop passage, `vl.spacing_upper` and `vl.voice_crossing` findings on
  the melody-C1 pair and `vl.unresolved_leading_tone` findings on the melody MUST have severity `info` (observation);
  the same rules on other pairs and voices are verdicts with severity `warning`. Pop means the passage texture `pop`; the
  melody is the first voice in role order and C1 the second, before separation. `info` findings carry evidence
  `scope: "convention"`, `kind: "observation"`; all other version 2 findings `sourced` / `verdict`.
- **FR-008 (V13)**: Under version 2 the voice-leading checker and the cadence checker MUST accept an input declaration
  "performed" and a preprocessing step; a performed input without the declared step `pre/1` MUST be refused with
  `theory.preprocessing_missing` naming the input, and a performed declaration under version 1 is refused
  `theory.notes_invalid`; with `pre/1` the checker MUST apply it (onset and end snap to the nearest PPQ/4 or PPQ/6 point
  within PPQ/16 ticks inclusive, i.e. 120 or 80 within 30 at PPQ 480, PPQ/4 first on a tie; a note keeps at least one
  grid step (120 when its start is on the PPQ/4 grid, else 80); a rest shorter than PPQ/4 (120) inside a line, or an
  overlap of at most PPQ/16 made by snapping, is closed by moving the earlier note's end to the next onset), record `preprocessing: "pre/1"` in the report and list as diagnostics each note still off the grid (`{tick, voices,
  reason: "off_grid"}`) and each finding whose tick is the onset of such a note in one of its source voices. For score
  input the cadence entry point runs the unchanged checker with the MG-885 version 2 quantisation guard.
- **FR-009**: Version 2 findings and reports MUST carry `definitions_sha256` = the version 2 hash and keep the finding
  schema `mg.theory.finding/1`; version 2 reports MUST carry `definitions_version: 2`.
- **FR-010**: On every version 2 development fixture the product voice-leading findings (vl.* matching keys) MUST equal
  the reference's version 2 findings (matching key of TD 15: rule id, subtype, voices, tick, over every `vl.*` rule
  including `vl.dim_to_perfect_fifth`), and on the twelve fixtures of the acceptance list they MUST equal the label's
  `expected` and avoid its `expected_absent` rules; severity MUST also match on those twelve.
- **FR-011**: The cadence checker on `cd.pac_appoggiatura_nct` (chord-map mode) MUST report PAC with top 72, matching the
  label.
- **FR-012**: The frozen seam code map files (the MG-753 cadence checker sources, the seam code, the melody helpers and
  the MG-736 key estimator) MUST stay byte-identical; the cadence-side version 2 entry point lives in a new file and
  calls the unchanged checker. `governance.r6_seam_contract_frozen` MUST pass with no new deviation.
- **FR-013**: The seven MG-877 rows of the MG-725 dispositions table MUST be updated to a fixed disposition naming
  MG-877, the product file and the test `core.r6_theory_v2_checkers`.
- **FR-014**: The product sources and the new test MUST not name the reference implementation path (independence rule).
- **FR-015**: Qt-free core: all changes are in mg_core (no Qt, no I/O in the checkers). Offline: no provider, no
  network, no spend; nothing is sent or resent.
- **FR-016**: Evidence: CTest `core.r6_theory_v2_checkers` prints one line `r6_theory_v2_checkers_check: OK` with the
  counts `acceptance=12/12`, `oracle=ran`, the passages compared and `mismatches=0`; the existing tests named in the
  ledger acceptance and the slot's full Release ctest log are the other evidence.
- **FR-017**: No-peek rule: tests use the version 2 fixtures and constructed passages only; no seam, cadence or key
  measure runs on boundary-aware output of the R6-004 songs or the E17 variants, and nothing reads out/r6-holdout.
- **FR-018**: A later label or reference change (for example MG-887 on two `hn.seventh_held_chord_tone` labels) that
  makes the product disagree is handled by a new MG id (product change) or by listing the passage with its deciding
  sentence in the test's known-label-defects list; it never silently passes.

### Key Entities

- **Definitions version**: 1 (frozen, default) or 2 (delta file plus amendment A1); selects rules and the hash recorded.
- **Separated line**: a monophonic line split from an overlapping voice by `sep/1`; keeps a link to its source voice.
- **Preprocessing declaration**: input kind (score or performed) and step (`pre/1` or none).
- **Diagnostic**: a finding that touches input still off the grid after `pre/1`; reported apart from findings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 12 of 12 acceptance fixtures agree with their labels and with the reference under version 2.
- **SC-002**: 100% of version 2 development fixtures checked agree with the reference on vl.* matching keys (0 mismatches).
- **SC-003**: Version 1 results of all existing voice and cadence tests are unchanged (the existing tests pass without edits).
- **SC-004**: A performed input without declared preprocessing is refused in 100% of tries, for both checkers.
- **SC-005**: 7 of 7 disposition rows read fixed with MG-877.
- **SC-006**: 0 bytes changed in the files of the frozen seam code map.

## Assumptions

- Independence limitation (stated honestly): the agent implementing this feature read the reference source while
  scoping the seam question; product readings are written from the definitions text, amendment A1 and the protocol's
  reading decisions, but the oracle comparison is not a fully blind cross-check. E51 keeps its own blind measures.
- The reference (MG-875, reference version 2) is correct where it agrees with the labels; product follows its readings
  RD-V2-1..7 where the text leaves a choice, but is written from the definitions text (B5).
- MG-887 (pending, labels and reference only) may later change two `hn.seventh_held_chord_tone` labels and the reference;
  the oracle comparison follows whatever the reference says at test time.
- No CLI change: `studio theory check` stays on version 1 (E51's version 2 secondary is a later feature).
- `sep/1` in the realised-notes cadence scope is MG-890 (seam deviation 3), not this feature.
- The MG-728 reference already carries version 2 (MG-875); no reference change is needed here.
