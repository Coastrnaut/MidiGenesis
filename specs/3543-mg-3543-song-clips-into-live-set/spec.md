# Feature Specification: Song clips into a saved Ableton Live set (study)

**Feature Branch**: `feat/mg-3543-ableton-study` (folder `specs/3543-mg-3543-song-clips-into-live-set`)

**Created**: 2026-12-18

**Status**: Draft (study)

**Input**: MG-3543. Study only: can a MidiGenesis song be placed as clips into a copy of the owner's saved Ableton
Live 12 set, so that the owner's instruments, effects and mix stay as set up, and what would a build need? A private
file-level prototype (December 12) says it looks feasible. Building it would change MG-295's decision ("no
automatic DAW control, project file (.als) generation or plugin hosting"). Ledger acceptance: the owner's trial in
Live decides; until then nothing is built and the item stays a study.

## Clarifications

### Session 2026-12-18

- Q: Does this study produce a new trial file? → A: No. The private prototype already wrote one in the owner's
  private folder; the study points to it in words and repeats its look-for list. Nothing new is generated.
- Q: What ledger state follows from this work? → A: The item stays pending as a study. This work does not make it
  pass; the lead records the owner's trial outcome later (FR-009).
- Q: Should the study compare the REAPER-automated route, given the owner's DAW rule? → A: Yes, briefly: MidiGenesis
  already automates REAPER; a Live route matters only because the owner's instruments and mix live in his Live
  template. The study states this trade-off (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The owner learns whether it can work and what it would cost (Priority: P1)

The owner composes albums with one Live template (one MIDI track per lane, his own instruments) and today gets each
song in by importing a MIDI file by hand. He wants to know, before anything is built, whether MidiGenesis could
write each song straight into a copy of that template, what is known, what only Live can prove, what the risks are,
and roughly what a build would take.

**Why this priority**: it is the whole purpose of the study; it decides whether a build is worth starting.

**Independent Test**: a reader with no access to the private prototype can answer, from the study alone: is it
feasible on file evidence, which facts are untested in Live, what are the risks, what decision changes, what would
the build refuse, and what is the size estimate.

**Acceptance Scenarios**:

1. **Given** the study, **When** the owner reads the answer, **Then** it states feasibility on file evidence only
   and says plainly that nothing was tested in Live.
2. **Given** each finding, **When** a reviewer checks its origin, **Then** it names its source: a public page, a
   repository file, or the private prototype (described, not committed).
3. **Given** the study, **When** the owner looks for the risks, **Then** each risk has a stated mitigation or a
   reason it cannot be mitigated without Live.

---

### User Story 2 - The owner decides with one short, optional trial (Priority: P1)

**Independent Test**: the trial steps fit in about five minutes, need no saving in Live, and each step has an
observable pass sign.

**Acceptance Scenarios**:

1. **Given** the trial protocol, **When** the owner chooses to run it, **Then** he knows exactly what to open, what
   to look for (no warning, lane count, locators, tempo, metre change) and that he closes without saving.
2. **Given** the owner does not run the trial, **When** the item is reviewed, **Then** it stays a study: nothing is
   built, and no document claims Live support.
3. **Given** the trial result, **When** it is recorded, **Then** the next step follows the decision rule in the study
   (build, adjust, or close) and MG-295's decision is changed only by an owner decision.

---

### User Story 3 - The safe path stays available (Priority: P2)

**Independent Test**: the study names the existing plain MIDI import route and what it already gives.

**Acceptance Scenarios**:

1. **Given** the study, **When** the owner wants songs in Live today, **Then** it points to the plain MIDI import
   route and the per-lane file fallback, with what public sources say about track order, names, channels, tempo and
   markers.

### Edge Cases

- The owner's template is saved by a newer or older Live version than the one the study read.
- A lane is renamed, duplicated, frozen or missing in the template.
- The song uses a metre or tempo change (all factory sets read were 4/4).
- Drum or articulation keys do not match the instrument loaded on a lane.
- The template references samples outside its project folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The study MUST state its question and answer it on file evidence only, marking every Live behaviour
  as untested.
- **FR-002**: Every finding MUST name its source: a public page (URL), a repository path, or the private prototype
  report (described in words). No private file, song title or song data is committed; only the private study
  folder is named, so the owner can find the trial file.
- **FR-003**: The study MUST list what only Live can prove, the risks with mitigations, and the decision it would
  change (MG-295's exclusion of .als generation).
- **FR-004**: The study MUST describe what a build would do and refuse, its inputs and outputs, its place under the
  constitution (Qt-free core, no network, no download), the unanswered dependency question (reading and writing the
  compressed set file), the tests possible without Live, and a size estimate marked as an estimate.
- **FR-005**: The study MUST give a trial protocol of about five minutes with observable pass signs, optional for the
  owner, with no save in Live, and a decision rule for each outcome.
- **FR-006**: The study MUST name the existing plain MIDI import route as the safe path, with public-source answers
  on track order, names, channels, tempo and markers, and the per-lane fallback.
- **FR-007**: No product code, test, CMake file or docs/ file is added or changed; the study lives in this spec
  folder only.
- **FR-008**: No document claims a tested Live setup. Owner rule (2026-12-09, Round 8 amendment 001): DAW work is
  automated with REAPER scripts and no manual Ableton step is required, so the trial is the owner's free choice and
  never a gate step.
- **FR-009**: The item stays a study (not recorded pass) until the owner's trial outcome is recorded; the spec folder
  records the study, not a delivered feature.
- **FR-010**: The study MUST state briefly how the Live route compares with the existing REAPER-automated route
  (what each keeps of the owner's sounds and what each needs from the owner).

### Key Entities

- **Template set**: the owner's saved Live set, one MIDI track per album lane, instruments loaded, arrangement empty.
- **Song copy**: a copy of the template with the song's notes as arrangement clips, tempo, metre and locators.
- **Lane table**: which song part goes to which template track, with key changes per lane.
- **Trial file**: a set with named lanes, no instruments and one song, for the owner's optional check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of findings carry a source label (public, repository or private prototype).
- **SC-002**: 0 statements claim Live behaviour as tested.
- **SC-003**: the trial protocol has at most 5 look-for items and takes about 5 minutes.
- **SC-004**: 0 files outside this spec folder are added or changed.

## Assumptions

- The owner runs Live 12.4 (repository record: docs/guides/professional.md DAW table).
- The private prototype report (December 12) is read in full by the study author; only its findings are summarized.
- Public pages that were seen only as search summaries are marked as such and treated as weaker evidence.
- Reversible lead decision: the trial stays optional and owner-initiated, consistent with Round 8 amendment 001.
