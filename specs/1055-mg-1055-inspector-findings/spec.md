# Feature Specification: Inspector findings and opt-in findings JSON

**Feature Branch**: `round8/mg-1054-1058-findings` (group G13; spec folder `specs/1055-mg-1055-inspector-findings`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1055 (Round 8, handle F13-b, group G13, wave 3). Plan entry "MG-1055 — F13-b" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §R8F13 ("small actionable
hard vs advisory inspector, location") and §6 R8F21-AC01, AC02, AC03. Predecessors MG-1054 (finding record, location
format, actual-event checks) and MG-1038 (product/oracle SMF overlap compare). Shared files S19 (inspector) and S20
(CLI command table). Implementation starts after MG-1054 is implemented in this branch and MG-1038 is reported done.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (no blocking questions).

- Q: What does `--findings` include when a brief is given? → A: The MG-1054 brief checks plus the inspector checks
  (hanging note only for `.mid` inputs, where an import report exists; register clash always), in one
  `midigenesis.findings/1` document.
- Q: Does every inspector description recompute the findings? → A: No. The existing inspector description stays
  byte-identical and unchanged in cost; a separate call takes findings computed once per published song and filters
  them to the selection, so existing inspector tests keep their results.
- Q: How is the register overlap of two parts measured? → A: Over the ticks where both tracks have a sounding note in
  the section, take each track's lowest and highest sounding pitch; overlap = min(high A, high B) - max(low A, low B)
  in semitones; a clash needs overlap >= 7 and co-sounding ticks >= 25% of the section's ticks.
- Q: Does the MCP tool `evaluate.adherence` also gain findings? → A: No; this feature covers the two CLI routes
  only. The MCP tool keeps its current output (a later feature may add it).
- Q: What happens with `--findings` for a `.mgproj` input that cannot carry an import report? → A: The hanging-note
  check is reported once as `not_estimable` (no import report), never silently skipped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hanging note is a located hard issue (Priority: P1)

A person imports a MIDI file whose lead has a note-on with no note-off. The import closes the note at the end of its
track. The inspector shows a hard issue at that note's exact position, and nothing repairs or saves the song by itself
(R8F21-AC01).

**Why this priority**: a hanging note is the most common real defect in imported files and the only hard issue the
inspector raises without a brief.

**Independent Test**: a synthetic SMF byte fixture with one note-on without note-off; import it; compute inspector
findings; compare with a golden findings document; check the song bytes are unchanged after inspection.

**Acceptance Scenarios**:

1. **Given** the synthetic file (lead pitch 64 on at tick 960, no note-off, track end at tick 3840), **When** the song
   is inspected with the import report, **Then** one hard `note.hanging` finding is reported, located at the lead
   track, position 1.3.0, span [960, 3840), with the closed note's id, and the findings JSON equals the golden file.
2. **Given** the same song, **When** inspection runs, **Then** the song (canonical serialisation) is byte-identical
   before and after, and the finding offers a repair preview (end at the next onset of the same pitch or one beat)
   that is described but never applied (negative: repair not silently saved).
3. **Given** a clean file, **Then** no `note.hanging` finding is reported.

---

### User Story 2 - An intentionally empty section is not an error (Priority: P1)

A brief says the breakdown has no drums (the drums role is excluded there) while the verse requires drums
(R8F21-AC02).

**Acceptance Scenarios**:

1. **Given** sections verse (drums required) and breakdown (drums excluded, no drum notes), **When** findings are
   computed, **Then** no finding about missing drums is reported for the breakdown.
2. **Given** the same brief and a planted verse with no drum notes, **Then** one hard `form.required_role_missing`
   finding is located at the verse (negative: a real missing role elsewhere is still caught).

---

### User Story 3 - Crowded registers are measured, advisory only (Priority: P2)

Two pitched parts play in the same range at the same time (R8F21-AC03).

**Acceptance Scenarios**:

1. **Given** a pad and a lead whose sounding pitch ranges overlap by at least 7 semitones while both sound for at
   least 25% of a section, **When** findings are computed, **Then** one advisory `register.clash` finding per track
   pair and section reports the measured overlap (semitones and the co-sounding share) and the location of the
   section; its message never states that the passage is dissonant or wrong.
2. **Given** two parts in separate registers (overlap below 7 semitones) or never sounding together, **Then** no
   `register.clash` finding is reported.
3. **Given** drums or percussion tracks, **Then** they are never part of a register clash.

---

### User Story 4 - Findings on demand from the command line (Priority: P2)

A script or agent runs the adherence check and asks for the located findings too.

**Acceptance Scenarios**:

1. **Given** `midigenesis adherence SONG --brief BRIEF --findings`, **When** it runs, **Then** the output document
   gains a `findings` member holding the `midigenesis.findings/1` document (MG-1054 checks plus the inspector checks
   of stories 1-3); exit code 0 even with hard findings.
2. **Given** the same command without `--findings`, **Then** the output is byte-identical to today's.
3. **Given** `studio adherence --plan P --brief B --score S --findings`, **Then** the result gains the same `findings`
   member; without the flag the result is unchanged.

---

### User Story 5 - The inspector shows the findings for what is selected (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a song with findings and a selection of notes, a track or a range, **When** the inspector describes the
   selection, **Then** it lists the findings whose location overlaps the selection (hard first, then advisory, each
   with its one-line location text) and their counts.
2. **Given** nothing selected, **Then** all song findings are listed.

### Edge Cases

- A dangling note whose position cannot be matched to exactly one closed note: the finding is reported song-wide at
  the warning tick with `smf_track`, with no track and no note id, still hard (as FR-001; research rulings 2026-12-10
  section 21, a7 D1: the import splits one SMF track into one composition track per channel and the import report has
  no SMF-to-composition map).
- No import report (song not imported from a MIDI file): the hanging-note check reports one `note.hanging` finding
  with status `not_estimable` and no location, never a silent skip.
- One pitched track only: no register clash.
- Brief absent: only the inspector checks of stories 1 and 3 run; no brief-based finding.
- `--findings` given twice: usage error (exit 2). (Research rulings 2026-12-10 section 21, a7 D2: the earlier "as
  other repeated options" was false; a repeated `--brief` or `--prompt` is accepted and the last one wins. Refusing
  those too would change CLI exit codes and is a backlog item under a new id, not this feature.)

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A `note.hanging` finding (hard) MUST be produced for each dangling note-on recorded by the SMF import
  report, located at the closed note (track, position, span, note id) when exactly one note of that imported track
  starts at that tick and ends at the track's last tick; otherwise (no match or several) song-wide at the tick
  (start tick = the warning tick), without track or note id, carrying the SMF track index as `smf_track` (lead
  decision at converge: the import splits one SMF track into one composition track per channel and the report has
  no SMF-to-composition track map). Without an import report (a `.mgproj` or studio workspace
  song) the check emits one `note.hanging` finding with status `not_estimable`, song-wide, no location ticks.
- **FR-002**: The hanging-note finding MUST carry a repair preview (text and the proposed end tick: the next onset of
  the same pitch in the track, else start + one beat) and MUST NOT change the song; applying a repair is MG-1057.
- **FR-003**: Section role findings MUST honour the brief's explicit emptiness: a role excluded from a section, or a
  section marked `silent`, never yields a missing-role finding for that section; a required role with no note starting
  in a section yields a hard `form.required_role_missing` finding (the MG-1054 rule).
- **FR-004**: A `register.clash` finding (advisory) MUST be produced for a pair of pitched tracks in a declared section
  of the song (or the whole song, [0, last note end), when the song declares no section) when, over the time both sound, their sounding pitch ranges overlap by at
  least 7 semitones and the co-sounding time is at least 25% of the section; it reports the overlap in semitones, the
  shared low/high pitches and the co-sounding share, and is located at the section with track = the first track of
  the pair (both track indices in the finding).
- **FR-005**: The inspector description MUST include the findings that overlap the current selection (notes by id,
  track by index, range by tick span, nothing = all) ordered hard first then by the MG-1054 order, with counts per
  severity.
- **FR-006**: `midigenesis adherence` MUST accept an opt-in `--findings` flag that adds `findings`
  (`midigenesis.findings/1`) to its JSON; without the flag the output is byte-identical to the current output.
- **FR-007**: `studio adherence` MUST accept an opt-in `findings` parameter (`--findings`) with the same effect on its
  result; without it the result is byte-identical; the studio command catalogue lists the new option. Its brief
  checks use the brief targets it already reads (key, tempo, metre, sections); without `--brief` only the inspector
  checks run (no brief-based finding is invented).
- **FR-008**: Inspection and findings are read-only, deterministic and offline; nothing is written, saved or sent.

### Key Entities

- **Inspector findings**: the MG-1054 finding records for one song, computed from the song, an optional import
  report and an optional brief.
- **Repair preview**: a described, unapplied change attached to a finding (code, text, proposed values).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The hanging-note fixture's findings JSON equals the golden byte for byte; the song hash is unchanged
  after inspection (R8F21-AC01).
- **SC-002**: On the breakdown fixture 0 false missing-role findings; on the planted verse exactly 1 (R8F21-AC02).
- **SC-003**: On the crowded fixture exactly the expected clash findings with the hand-computed overlap and share; on
  the separated fixture 0 (R8F21-AC03).
- **SC-005 (evidence)**: SC-001..SC-003 by `core.inspector_findings` (tests/core_standalone/inspector_findings_check.cpp,
  golden tests/fixtures/inspector_findings/hanging_note.findings.json, log `inspector_findings_check: OK`); SC-004 by
  `cli.adherence`, `cli.r6_studio_adherence` and `core.shell_inspector` in the targeted run log.
- **SC-004**: Without `--findings`, the adherence outputs on the existing adherence test inputs are byte-identical to
  before (100% of existing CLI/studio adherence tests pass unchanged).

## Assumptions

- The 7-semitone and 25% thresholds are documented defaults for an advisory measure, not a quality judgement.
- The import report's dangling-note warning keeps its current fields (track and tick); the pitch is matched from the
  composition, so the SMF reader (MG-1038's file) is not edited here.
- The studio GUI panel that renders inspector rows is unchanged; the findings are part of the inspector data the
  panel and tests read.
