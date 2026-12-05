# Feature Specification: Whole-mix register planner

**Feature Branch**: `feat/mg-638-register-planner` (spec directory `638-mg-638-whole-mix-register-planner`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-638 Whole-mix register planner: Suggest register bands per role and flag overlaps across the whole mix from MGL, the studio and MCP (research EP-17). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: The suggested layout lowers register collisions on the lab songs; suggestions are proposals only. Preserve existing functionality and approved Round 4 decisions."

**Research basis**: docs/lab/engineering-plan.md EP-17 ("Clashes fell from 0.68 to 0.11 with a whole-mix layout"),
docs/lab/songs/TRIAL.md finding 3 (part-by-part registers made synthwave clashes worse, 0.46 to 0.66; a whole-mix
layout cut them to 0.11), docs/lab/songs2/NOTES.md ("Stack the bands, then check with collide.py": collisions come
from two accompaniment parts sharing a band; a sustained pad above the lead cut 0.39 to 0.03), and
docs/lab/songwriter-guide.md "Arrangement and registers".

**Divergence note**: the Round 5 plan names MG-637 (plan directive realization) as the conservative predecessor.
This feature was built from main `0d8d4a91` (which contains MG-617, MG-619, MG-623 and MG-627) while MG-637 was not
started and MG-636 was in progress in another slot; it touches neither the directive realization nor the per-section
engine fallback, so neither blocks it. Before merge the branch took in main with MG-637 merged (directive realization
changes compiled notes), and the lab measurement (SC-001) was re-run on the merged build.

## Definitions

- **Pitched part**: a track whose role is not Drums or Percussion and which is not on the percussion channel.
- **Register collision** (the measured quantity, identical to the product metric
  `arrangement.register_collisions` and to the lab helper docs/lab/songs2/collide.py):
  a note of a pitched part collides when it overlaps in time a note of another pitched part whose pitch is within
  2 semitones. The collision rate is colliding notes divided by all pitched notes (0 when there are none).
- **Sustained part**: an engine track whose engine, probed at its band (MG-619 engine probe), keeps on average at
  least 0.75 notes sounding (the threshold the plan lint uses for `lint.band.sustained_overlap`, so the planner and
  the lint share one threshold).
- **Register band**: an inclusive MIDI pitch range low..high (the MGL `REGISTER low..high` clause for engine tracks; for
  a score track, the range its notes occupy).
- **Co-sounding parts**: two pitched parts that both play (unmuted) in at least one shared section (plan) or whose
  notes overlap in time (score).
- **Overlap flag**: a pair of co-sounding parts whose bands overlap, with the overlap in semitones, the shared
  sections and the measured collisions between the two.
- **Layout proposal**: a set of suggested bands (plan) or octave shifts (score) per part, with the collision rate
  before and after; it is never applied without a separate, explicit acceptance.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented, reversible defaults (owner rule: work autonomously; no owner blocker found,
no approval invented).

- Q: How is "lowers register collisions on the lab songs" demonstrated without editing docs/lab? → A: A measuring
  script under `scripts/` reads the 16 lab plans read-only, runs the Release CLI planner and compiler over seeds
  1-3 in a temporary output folder, and records two comparisons per song in `.autonomy/evidence/MG-638/`: (a) the
  song as written vs the suggested layout, (b) the song with every REGISTER removed ("no layout", the lab's starting
  point) vs the suggested layout for that plan. A committed fixture plan covers the same claim in CTest.
- Q: Which entry points carry the planner? → A: CLI `midigenesis mgl registers PLAN [--seeds 1,2,3] [--json]
  [--out FILE]`; MCP tool `mgl.registers` (read-only, MGL text in); studio menu Tools > "Register planner..."
  opening a modal review dialog on the current song, also reachable from the command
  palette.
- Q: What does the studio proposal change, and how is it accepted? → A: Only whole-octave shifts of unlocked pitched
  tracks; accepted with one "Apply proposal" press, committed as one approval through the existing document approval
  path (stale and lock refusals unchanged); Cancel/close writes nothing. No proposal state is persisted; reopening
  recomputes it.
- Q: How are THEME tracks and tracks without engines handled in plan mode? → A: They are fixed occupants: their
  compiled notes count for overlaps and collisions, they never receive a REGISTER suggestion, and the report marks
  them `fixed: theme`.
- Q: What happens when the plan cannot be compiled for one of the seeds? → A: The planner fails with
  `registers.compile` and the compile diagnostics; a candidate layout that fails to compile on any seed is discarded
  (reported in the candidate list), never suggested. The planner compiles with the engines the plan names and without
  the MG-636 per-section engine fallback: a section the named engine cannot write would be measured on a different
  engine's notes, so a plan or candidate that only compiles through a fallback counts as a compile failure here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - AI or author asks for a whole-mix layout of an MGL plan (Priority: P1)

An author (a person, Claude or Qwen writing MGL, or Claude Code over the CLI) has a plan whose parts were given
registers one by one (or none at all). They ask the planner for a whole-mix layout. The planner reports, per pitched
track, its role, its current band, a suggested band with a short reason, and the overlap flags of the current layout,
plus the measured collision rate of the current plan and of the suggested layout over fixed seeds. It can print the
plan with the suggested REGISTERs as new text, but never changes the input plan.

**Why this priority**: EP-17 is a plan-time check; AI authors write MGL and the lab shows register layout decides
clashes. This is the minimum useful slice.

**Independent Test**: run the planner on a plan with no REGISTERs whose pad and keys share the middle register;
the report lists a suggested band per engine track, flags the pad/keys overlap, and the suggested layout compiles
with a lower collision rate than the input; the input file is byte-identical afterwards.

**Acceptance Scenarios**:

1. **Given** a valid plan whose engine tracks have no REGISTER, **When** the planner runs, **Then** every pitched
   engine track gets a suggested band that lies inside the role's gate range and is at least as wide as the engine's
   register minimum, and the report shows collisions before and after.
2. **Given** a plan whose sustained pad and keys co-sound in the same band, **When** the planner runs, **Then** the
   pair is flagged with shared sections and measured collisions, and the suggestion separates them (or keeps them and
   says which section to mute when no free band exists).
3. **Given** a plan whose current layout is already better than any candidate layout, **When** the planner runs,
   **Then** it suggests keeping the current layout (no changes) and still reports the overlaps.
4. **Given** a plan with parse or validation errors, or one that fails to compile, **When** the planner runs, **Then**
   it returns the diagnostics and no suggestion.
5. **Given** the planner was asked to write the proposed plan to a file, **When** the target is the input path,
   **Then** it refuses; otherwise it writes only the new file.

---

### User Story 2 - MCP client gets a read/propose-only layout (Priority: P1)

A Claude Code session connected over MCP sends MGL text to a register planner tool and gets the same report plus the
proposed plan text. The tool reads no files, writes nothing and changes no workspace; the client decides whether to
use the proposed text.

**Why this priority**: the research trials show AI authors use MCP/CLI; EP-17 asks for the check in MCP.

**Independent Test**: call the tool with a plan; the structured output matches its declared schema, contains
suggestions, overlaps, collisions before/after and the proposed text; the tool is declared read-only and appears in
the regenerated catalogue and interop fixtures.

**Acceptance Scenarios**:

1. **Given** a valid plan, **When** the tool runs, **Then** the result contains per-track suggestions, overlap flags,
   collisions before and after, a `changed` flag and the proposed plan text.
2. **Given** malformed MGL, **When** the tool runs, **Then** it returns `ok=false` with parse diagnostics and no
   proposal.

---

### User Story 3 - Studio user reviews and approves a register layout for the current song (Priority: P2)

In the studio a person opens the register planner for the song on screen. It shows each pitched track's role,
current band, suggested band, the octave shift it proposes and why, the overlap flags, and collisions before and
after. Locked tracks and tracks with locked notes are shown as fixed and never shifted. Nothing changes until the
person presses the apply action; applying records one version (one undo step) through the song workspace, which
refuses stale or locked changes as for every other approval. Closing or cancelling changes nothing.

**Why this priority**: the studio is the AI-first home for people; it reuses the same core planner but is not
needed for the AI authoring loop.

**Independent Test**: offscreen, open the planner on a song whose pad and keys collide; the dialog lists the
proposal; cancelling leaves the song unchanged; applying produces one undo step whose collisions equal the shown
"after" value; a locked track is listed as fixed and its notes are unchanged.

**Acceptance Scenarios**:

1. **Given** a song with colliding parts, **When** the person opens the planner, **Then** the dialog shows the
   proposal and changes nothing.
2. **Given** the dialog is open, **When** the person applies, **Then** exactly the proposed octave shifts are made as
   one undoable step and the collision rate equals the shown after value.
3. **Given** a track is locked or has locked notes, **When** the planner runs, **Then** that track is fixed (never
   shifted) and labelled as locked.
4. **Given** no shift lowers collisions, **When** the person opens the planner, **Then** it says the current layout is
   kept and the apply action is disabled.
5. **Given** the song changed between opening and applying, **When** the person applies, **Then** the change is
   refused as stale and nothing is written.

### Edge Cases

- No pitched tracks, or a single pitched part: no overlaps; collisions 0; no suggestion changes.
- THEME tracks (fixed written pitches): the planner cannot move them with REGISTER; they occupy their written range,
  are reported as fixed, and other parts are planned around them.
- Engine that refuses every band of its role lane: keep the current band and report the reason.
- A REGISTER outside the role gate range: the suggestion is clamped inside the gate range.
- More co-sounding sustained parts than free bands: the remaining overlap is flagged with a mute hint for the shared
  sections instead of a band that leaves the gate range.
- Very large plans/songs: bounded work (fixed seeds, bounded candidate count, bounded overlap list).
- Drum tracks: never planned, never counted. A drums-only or theme-only plan is reported ok and unchanged with the
  note "no pitched parts: nothing to plan" (drums-only) or with every theme part marked fixed (theme-only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The planner MUST classify every pitched part by its role into a register layer (low, middle,
  melody, high) and suggest a band per role from a documented whole-mix lane table derived from the lab layouts.
- **FR-002**: Suggested plan bands MUST lie inside the range the hard gate checks for the track's role and program
  (the MG-618 gate range, the same one plan lint uses),
  and MUST be at least as wide as the engine's measured register minimum when one is known.
- **FR-003**: The planner MUST give at most one sustained harmony part per band among co-sounding parts when a free
  band exists, preferring to move a sustained pad above the melody (lab lesson), and MUST otherwise flag the remaining
  overlap with the sections where muting one part would resolve it. "Sustained" and the band-sharing rule are the
  ones the plan lint `lint.band.sustained_overlap` (MG-619) applies (see Definitions).
- **FR-004**: The planner MUST list overlap flags for the current layout: pair of parts, bands, overlap in semitones,
  shared sections, measured colliding notes per pair and a short hint (which part to move or which sections to
  mute).
- **FR-005**: The planner MUST measure the collision rate (definition above) of the current plan and of each candidate
  layout by compiling over fixed seeds (default 1, 2, 3), and MUST only suggest a changed layout whose mean collision
  rate is strictly lower than the current one; otherwise it MUST suggest keeping the current layout. "Keep" is the
  same on every surface: the report says `changed=no` (`"changed":false`, `chosen=current`), the proposed plan text
  is the input's canonical text, and the studio's apply action is disabled.
- **FR-006**: The planner MUST be deterministic: the same plan, seeds and engine catalogue give the same report.
- **FR-007**: The planner MUST never modify its input (plan document, plan file, song or workspace). Proposed plan text
  is a separate output.
- **FR-008**: A command-line entry MUST report the layout as text or JSON and MAY write the proposed plan to a new file
  given explicitly; it MUST refuse a target equal to the input path after path normalization (different spellings
  of the same file, such as `./x.mgl` or a `..` detour, are refused too).
- **FR-009**: An MCP tool MUST expose the plan report and proposed text, declared read-only, with input and output
  schemas, bounded input (MGL source of 1 to 262144 characters as for the other MGL tools; 1 to 3 seeds, each
  0..2147483647) and no file, network or workspace access.
- **FR-010**: For a song (score), the planner MUST propose per-track octave shifts (multiples of 12 semitones) that
  lower the measured collision rate, keeping every shifted note inside the gate range of its track, keeping the bass
  part lowest, and never shifting locked tracks or tracks containing locked notes.
- **FR-011**: The studio MUST present the score proposal (role, current band, suggested band, shift, reason, overlaps,
  collisions before/after, locked/fixed parts) and MUST change the song only when the person applies it; the change
  is one approval through the song workspace (stale and lock refusals apply) and one undo step.
- **FR-012**: The studio control MUST be keyboard reachable and named, and recorded in the studio capability map.
- **FR-013**: All errors MUST be reported with stable codes and never leave partial output files:
  `registers.parse` (the MGL text does not parse), `registers.invalid` (semantic, timeline or arrangement validation
  fails), `registers.compile` (the current plan fails to compile on one of the seeds), `registers.seeds` (empty seed
  list or more than 3 seeds), `registers.same_path` (CLI `--out` names the input file). A candidate layout that fails
  to compile is not an error: it is discarded and listed. A plan or song without pitched parts is not an error: it is
  reported ok, unchanged, with a note.

### Non-functional requirements

- **NFR-001**: The planner lives in the Qt-free core; no network, no provider calls, no Qt.
- **NFR-002**: Bounded cost: at most 5 candidate layouts and 3 seeds per plan, so at most (1 + 5) x 3 = 18
  compiles; score planning examines the octave offsets {0, -12, +12, -24, +24} per track, accepts a change only when it
  strictly lowers the colliding-note count, and stops after at most 4 passes.
- **NFR-003**: Existing MGL validate/lint/compile, MCP tools and studio behaviour are unchanged; existing fixture hashes
  are preserved (new tool entries are additive).
- **NFR-004**: Output text is sanitized and bounded (at most 64 overlap flags).
- **NFR-005**: The planner's collision measure MUST stay identical to the product metric
  `arrangement.register_collisions`; the core check `core.register_planner` compares both on fixtures (score and
  compiled plan) so they cannot drift.

### Key Entities

- **PartBand**: track name, role, layer, current band (or none), suggested band, fixed flag and reason, change flag.
- **OverlapFlag**: the two parts, their bands, overlap semitones, shared sections, colliding notes.
- **RegisterPlan**: parts, overlaps (current and suggested), collisions before/after per seed and mean, chosen
  candidate name, changed flag, proposed plan text (plan mode) or per-track shifts (score mode).

### Data ownership

- The plan text, song and workspace belong to the person. The planner reads them and returns a report; only the
  person's explicit acceptance (writing the proposed text to a new file, using the MCP output, or pressing apply in
  the studio) changes anything, and the studio change goes through the song workspace service like any approval.
- No new persisted data; nothing is sent anywhere.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the 16 lab songs (docs/lab/songs and docs/lab/songs2, read-only copies) the suggested layout's mean
  collision rate over seeds 1-3 is never higher than the current plan's (a changed suggestion is strictly lower; an
  unchanged one is equal), and it is strictly lower on at least half of the songs as written; with the songs'
  REGISTERs removed (the "no layout" starting point the lab began from), the suggestion lowers the mean collision rate
  on every song whose no-layout rate is above 0.05. Every song's numbers are reported, including those that do not
  improve.
- **SC-005**: No surface opens a network connection or calls a provider (core is network-free; MCP tool declared
  read-only with no capabilities beyond `mgl.read`).
- **SC-002**: A committed fixture plan without registers drops its collision rate after the suggested layout in an
  automated test.
- **SC-003**: In 100% of runs the input plan, file and song are unchanged unless the person explicitly accepts.
- **SC-004**: The studio proposal's after value equals the collision rate measured on the applied song.

## Assumptions

- Default seeds are 1, 2, 3 (the lab protocol). Seeds are an option.
- The lane table (FR-001) starts from the lab's winning layouts: bass about E1..A2, middle harmony about two octaves
  around G3, melody about C4..C6, a high layer about G5..A6 above the melody; values are documented constants.
- Score mode uses octave shifts only, so pitch classes and harmony are preserved.
- MCP surface is plan text only (the existing MGL tools' shape); a workspace-session score tool is a follow-up.
- Metric values are guards, not musical quality judgements; no listening claim is made.

## Non-goals

- Changing notes other than by octave shifts in the studio, re-voicing, or regenerating parts.
- Changing THEME pitches (a transpose hint may be printed, never applied).
- Automatic application of any suggestion, by any surface.
- New metrics in the metric catalogue, new provider behaviour or prompt changes (EP-18/EP-23 are separate).
