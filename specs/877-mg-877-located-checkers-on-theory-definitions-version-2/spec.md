# Feature Specification: Located checkers on theory definitions version 2 (V5-V8, V11, V13)

**Feature Branch**: `feat/mg-752-877-client-runbooks` (group branch: MG-752, MG-810, MG-814, MG-807, MG-822, MG-877)

**Created**: 2026-12-06

**Status**: Draft (specify..analyze only in this group: see "Implementation hold")

**Input**: User description: "MG-877: implement theory-definitions version 2 V5 (held or prepared tendency tones), V6
(time-based crossing persistence), V7 (`sep/1` voice separation and pop scope), V8 (ornamented tendency tones), V11
(`vl.dim_to_perfect_fifth`) and V13 (`pre/1` preprocessing of performed MIDI) in the located voice-leading checkers
(MG-742) and the cadence checker (MG-753), behind the definitions version so version 1 results stay byte-identical, and
carry the same changes into the MG-728 reference checkers." Scope and acceptance: ledger entry MG-877 (autocreator.md,
Round 6 amendment followups1206).

Predecessors: MG-742 (voice checkers), MG-753 (cadence checker), MG-874 (definitions version 2 and fixtures-v2),
MG-875 (reference maintenance), MG-651, MG-652.

## Implementation hold

The cadence checker files (src/theory/checkers_harmony.cpp, include/midigenesis/theory/checkers_harmony.h) are in the
seam contract's frozen code map (tests/r6/seams/seam_contract_frozen.cmake, `_code_files`). A change to them needs a
seam deviation entry with a new `code` map, and because the boundary-aware engine features (MG-760, MG-766) have
started, that entry needs `approved_by "owner ..."`. This group therefore runs specify..analyze only; implement and
converge wait for that owner-approved deviation (or for a lead decision to split the voice-checker part, whose files
are not in the map, into its own run).

## Clarifications

### Session 2026-12-06

Autonomous run, reversible lead decisions (no prompts.md section; engineering-only amendment).

- Q: How does a caller choose version 2? → A: By a definitions-version option on the checker options, default 1; no global switch.
- Q: Where do the V7 melody-pair results with severity info go? → A: In their own report section (`melody_pair`), kept apart from the chorale verdicts and never counted as verdicts.
- Q: How does a checker know an input is performed MIDI? → A: Only by the caller's declaration (input kind `performed`); no timing heuristic guesses it.
- Q: What if the product and reference checkers disagree on a version 2 fixture? → A: The test fails and names the fixture and both findings.
- Q: Does this feature contact a provider or change offline behaviour? → A: No: offline, Qt-free core, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Version 2 voice-leading verdicts (Priority: P1)

A researcher runs the located voice-leading checkers with definitions version 2 on the version 2 fixture set and gets
exactly the labelled findings for held or prepared tendency tones, crossing persistence, pop-texture separation,
ornamented tendency tones and the new diminished-to-perfect-fifth rule.

**Why this priority**: E51/E52 and the paper's checker validity rest on these labels; 7 MG-874 disposition rows wait on
this feature.

**Independent Test**: `core.r6_theory_v2_checkers` runs the product checkers on tests/r6/theory/fixtures-v2/ and
compares every scored label.

**Acceptance Scenarios**:

1. **Given** `lt.tied_into_i` and `sv.prepared_unresolved`, **When** checked with version 2, **Then** each has its
   tendency-tone finding at the held note's onset; **Given** `sv.prepared_resolved`, **Then** none (V5).
2. **Given** `vc.crossed_whole` and `vc.crossed_restruck`, **Then** each has one crossing finding with the same match key
   and evidence `persistence_ticks` 1920; `hn.crossing_one_onset` stays without a finding (V6).
3. **Given** `pf.crossed_pop`, **Then** its crossing finding is on C1-C2 with evidence `separation: "sep/1"`, and
   melody-pair spacing, crossing and leading-tone results have severity `info` in a separate `melody_pair` section (V7).
4. **Given** `hn.lt_retardation` and `hn.seventh_suspended`, **Then** no finding; **Given** `lt.passing_away`, **Then**
   a finding at B4's onset (V8).
5. **Given** `dp.similar`, **Then** one `vl.dim_to_perfect_fifth` finding at t2; **Given** `hn.dp_contrary`, **Then**
   none (V11).

---

### User Story 2 - Cadence checker with ornamented resolution (Priority: P1)

The cadence checker with version 2 classifies `cd.pac_appoggiatura_nct` as its label says (V4, V8 appoggiatura
resolution), and every version 1 cadence result stays byte-identical.

**Why this priority**: the cadence checker is part of the frozen seam measure; its version 1 output must not move.

**Independent Test**: `core.r6_theory_cadence_checker` (version 1 byte identity) and `core.r6_theory_v2_checkers`
(version 2 label).

**Acceptance Scenarios**:

1. **Given** the version 1 fixtures, **When** checked without a version option, **Then** the output bytes equal the
   committed version 1 results.
2. **Given** `cd.pac_appoggiatura_nct`, **When** checked with version 2, **Then** the label's cadence class.

---

### User Story 3 - Performed MIDI preprocessing (Priority: P2)

A performed or humanised MIDI input is checked only after the declared preprocessing `pre/1`; the report records it.
Input without a declared preprocessing step is refused with a named reason, and input still off the grid after `pre/1`
is reported as diagnostic, not verdicts.

**Why this priority**: it protects verdicts from timing noise, but no fixture verdict depends on it.

**Independent Test**: `core.r6_theory_v2_checkers` plants a performed input with and without `pre/1`.

**Acceptance Scenarios**:

1. **Given** a performed input and no preprocessing declared, **Then** the checker refuses it and names the missing
   step.
2. **Given** the same input with `pre/1`, **Then** onsets and ends within 30 ticks (PPQ 480) of the PPQ/4 or PPQ/6 grid
   snap to it, rests under 120 ticks are bridged, and the report records `preprocessing: "pre/1"`.

---

### User Story 4 - Reference checkers agree (Priority: P2)

The MG-728 reference checkers (reference version 2 since MG-875) and the product checkers agree on every version 2
label; a reference defect found on the way is fixed under a reference version bump with a change-log entry.

**Why this priority**: independent agreement is the validity evidence; reference maintainers never edit product
sources.

**Independent Test**: `governance.r6_theory_reference` and `governance.r6_theory_definitions_v2`.

**Acceptance Scenarios**:

1. **Given** fixtures-v2, **When** the reference runs with version 2, **Then** every scored label of V5-V8, V11 and V13
   matches and the product and reference findings agree.

### Edge Cases

- No definitions version given: version 1 (default), byte-identical to today's output.
- A tendency tone held from before the ending span: the finding's location is the held note's onset, which may lie
  before the span (V5).
- A crossing that stops because a voice stops sounding: persistence ends there (V6).
- A non-polyphonic track: `sep/1` leaves it as one line and records no `separation` (V7).
- More than one note between the tendency tone and its resolution: not resolved (V8 item 1).
- A rest between t1 and t2: no `vl.dim_to_perfect_fifth` transition (V11, D5).
- A score input (not performed): `pre/1` is not required.
- Python not available to the core test: `core.r6_theory_v2_checkers` checks the product checkers against the
  fixtures-v2 labels only and prints `reference skipped`; agreement with the reference then follows from both matching
  the same labels, because `governance.r6_theory_reference` (Release suite) checks the reference against them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The located voice-leading checkers MUST accept a definitions version (1 default, 2) and, for version 2,
  apply V5, V6, V7, V8 and V11; findings record `definitions_sha256` of the version 2 file.
- **FR-002**: The cadence checker MUST apply V8 (appoggiatura resolution) for version 2 and stay byte-identical for
  version 1.
- **FR-003**: Version 1 results of every existing checker test MUST stay byte-identical.
- **FR-004**: V13: an input the caller declares performed MUST be refused without a declared preprocessing step (named
  reason); with `pre/1` the report records it and off-grid residue is diagnostic only. No heuristic detects performed
  input.
- **FR-005**: The reference checkers already implement version 2 (reference version 2, MG-875). MG-877 compares the
  product checkers against them; a disagreement traced to the reference is fixed only under a reference version bump
  with a change-log entry (MG-875 process), and reference maintainers do not edit product checker sources.
- **FR-006**: Every one of the 7 MG-874 version 2 disposition rows (MG-725 #3, #4, #5, #10, #18, MG-742 M4, MG-742
  P-RD1) MUST name MG-877 and carry a fixed disposition.
- **FR-007**: The product checkers stay in the Qt-free core; no I/O, deterministic.
- **FR-008**: Any change to a file of the seam contract's frozen code map MUST come with an owner-approved seam
  deviation entry and new code hashes before it merges (governance.r6_seam_contract_frozen).
- **FR-009**: Offline only; no provider, no network, 0 USD.

### Key Entities

- **Definitions version**: 1 or 2; selects the rule texts and the `definitions_sha256` recorded in findings.
- **Finding** (`mg.theory.finding/1`): rule, location, voices, severity, evidence (adds `persistence_ticks`,
  `separation`, `preprocessing`).
- **Preprocessing step** `pre/1`: grid snap and short-rest bridge for performed MIDI.

## Success Criteria *(mandatory)*

- **SC-001**: 12 of 12 version 2 labels of V5-V8 and V11 (`lt.tied_into_i`, `sv.prepared_unresolved`,
  `sv.prepared_resolved`, `vc.crossed_whole`, `vc.crossed_restruck`, `pf.crossed_pop`, `hn.lt_retardation`,
  `hn.seventh_suspended`, `lt.passing_away`, `cd.pac_appoggiatura_nct`, `dp.similar`, `hn.dp_contrary`) match for the
  product and the reference checkers.
- **SC-002**: 100% of version 1 fixture results byte-identical.
- **SC-003**: A performed input without declared preprocessing is refused in 1 of 1 planted cases.
- **SC-004**: 7 of 7 disposition rows name MG-877 with a fixed disposition.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_cadence_checker|core\.r6_theory_v2_checkers|governance\.r6_theory_reference|governance\.r6_theory_definitions_v2)$"` passes.

## Assumptions

- Definitions version 2 (MG-874) and fixtures-v2 are frozen and on main.
- The version option defaults to 1, so existing callers (seam metrics, studio theory) are unchanged.
