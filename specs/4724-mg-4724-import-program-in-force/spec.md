# Feature Specification: Import reads each part's program from the whole file (program reading v2, MG-4724)

**Feature Branch**: `spec/mg-4724-program-roles` (spec only; the build branch is the plan's choice)

**Created**: 2026-12-25

**Status**: Draft (revised after the outside judge J4724, 2026-12-25)

**Input**: MG-4724 (research R262, ruling 277, 2026-12-25). Today's role reading of a MIDI import, `program_v1` (the
default for analysis and command-line imports), takes a part's program (its General MIDI instrument) only from a program
change at tick 0 in the same file track (MTrk) as the part's notes. A program change later than tick 0, or one written
only on a separate set-up track of a format 1 file, is not used: the part keeps program 0 (Acoustic Grand Piano). So a
part set to a GM bass program (33 to 40, numbers 32 to 39 counted from 0) is not read as the bass, and the import then
says "no track has a bass program" and picks a bass by register, which can be untrue. Research measured this on 1,230
Lakh files: 39% had a guessed bass or none, while most of them set a GM bass program somewhere. Dependencies: MG-4177
(role readings `program_v1` and `names_v2`, the readers' contract), MG-2234 (bass by register), MG-3552 (tracks without
a program), MG-3591 (MIDI port per file track).

**Numbering in this spec**: channels are written 1 to 16 as musicians count them (channel 10 is the drum channel; in
the file it is channel byte 9). Programs are written counted from 0 as stored in the file (33 = GM "Electric Bass
(finger)", which GM lists as 34).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A bass set up the usual ways is read as the bass (Priority: P1)

A researcher or a command-line user opens a MIDI file with the new reading, `program_v2`. The file sets its bass
channel's instrument to a GM bass program in one of the common ways: a program change a little after tick 0, a program
change on a separate set-up track (format 1), or a reset to program 0 followed by the bass program before the first
note. The part on that channel is read as the bass, with its bass program, and no register guess is made.

**Why this priority**: This is the defect. Without it every later count that depends on roles (bass metrics, the CHART
profile research will recompute) starts from a wrong bass on a large share of real files.

**Independent Test**: Planted synthetic MIDI files, one per cause. In every planted file the bass part is low and plays
one note at a time, so that without the fix the register guess would fire. Under `program_v2`: the part's program is the
planted bass program, its role is bass and no register-guess warning is given. Under `program_v1`: the part's program is
0 and it is not a bass by program (the register guess fires). Deleting the fix turns every case red.

**Acceptance Scenarios**:

1. **Given** (cause a, late program) a format 1 file whose bass track plays on channel 2, low and one note at a time,
   and sets program 33 at tick 240, before its first note at tick 480, **When** it is opened with `program_v2`, **Then**
   that part's program is 33, its role is bass, the register-guess warning is not given and the exported file sets
   channel 2 to program 33 before its first note; **and when** it is opened with `program_v1`, its program is 0 and the
   register guess takes it as the bass.
2. **Given** (cause b, set-up track) a format 1 file whose first track holds only a program change on channel 2 (33 at
   tick 0) and whose second track plays channel 2's low one-voice notes with no program change, **When** it is opened
   with `program_v2`, **Then** the part on channel 2 has program 33 and the bass role, no warning, and it is not listed
   among the tracks without a program (FR-005); under `program_v1` it has program 0, is listed among the tracks without
   a program, and the register guess takes it.
3. **Given** (cause c, two programs on one channel) a file whose bass track sets program 0 at tick 0 and program 33 at
   tick 120, before its first low one-voice note at tick 480, **When** it is opened with `program_v2`, **Then** the part's
   program is 33 (the last program in its own track at or before its first note) and its role is bass, no warning, and
   the export sets channel 2 to 33 before the first note; under `program_v1` its
   program is 0 (the tick-0 program), the program change at tick 120 stays a control, and the register guess takes it.
4. **Given** (cause d, reset then bass at the same tick) a format 1 file whose first set-up track resets channel 2 to
   program 0 at tick 0, whose second set-up track sets channel 2 to 33 at tick 0, and whose third track plays channel 2's
   low one-voice notes with no program change, **When** it is opened with `program_v2`, **Then** the part's program is 33
   and its role is bass (at equal ticks the later event in merged file order wins); under `program_v1` it has program 0
   and the register guess takes it.
5. **Given** (guard g, own track first) a format 1 file whose first file track is the bass track, setting channel 2 to
   33 at tick 0 and playing low one-voice notes from tick 480, and whose later file track sets channel 2 to program 0 at
   tick 0 and again at tick 240, **When** it is opened under either reading, **Then** the part has program 33 and the
   bass role under both: under `program_v2` its own track's program wins over the later changes of other tracks (a rule
   that read only merged order would give 0 and fail); under `program_v1` its own tick-0 program gives 33.
6. **Given** (case e10, later part on a shared channel) a file in which track A plays channel 2 as a bass from tick 0
   with its own program 33, track C sets channel 2 to program 0 at tick 1000, and track B plays channel 2 from tick 2000
   with no program of its own, **When** it is opened with `program_v2`, **Then** A has program 33 and the bass role, and
   B has program 0 (the program in force at B's own first note) and is not a bass by program, as under `program_v1`.
7. **Given** each planted file above, **When** it is opened with `program_v1` (or with no reading named), **Then** the
   exported song bytes and the whole import report (warnings with their text, tracks without a program, source tracks,
   roles, programs) equal the values pinned from today's build before the change.

---

### User Story 2 - Nothing already recorded changes (Priority: P1)

Every reader that does not ask for `program_v2` (charts, metrics batches, the v4 target, checks, evidence tools, the
studio window's own import, every recorded experiment) reads exactly as before, so every frozen hash, golden file and
recorded result stays valid.

**Why this priority**: Recorded results, frozen hashes and the current CHART lock depend on `program_v1`. A silent change
would invalidate them.

**Independent Test**: Pinned expected output (SHA-256 of the exported MIDI and of the whole import report) of today's
build for every planted file, compared under `program_v1` after the change; the existing golden, song-open and MG-4177
suites pass unchanged; a sweep of every reader in the contract's reader list shows each still passes `program_v1` (or
`names_v2` for the studio window).

**Acceptance Scenarios**:

1. **Given** any MIDI file, **When** it is opened with `program_v1` or `names_v2`, **Then** the song and the import
   report, including every warning text, are byte for byte today's.
2. **Given** the 183 delivered factory songs (research list R261), **When** each is opened under both readings, **Then**
   the per-part roles from the import and the metrics are the same (smoke check, FR-011).

---

### User Story 3 - Under program_v2 the register guess says which rule applied (Priority: P2)

When the import reads with `program_v2` and still has to guess a bass by register, its warning says why: no part is a
bass by its program under `program_v2`, so the lowest one-voice part was taken by register. Under `program_v1` and
`names_v2` the warning keeps today's exact text.

**Why this priority**: The person can tell a real "no bass program" under the full-file reading from today's reading;
it is a message, smaller than the reading itself.

**Independent Test**: A planted file with no bass program anywhere and one low one-voice part, opened under each reading:
the warning code stays `import.bass_from_register`; under `program_v2` the text names the rule; under `program_v1` and
`names_v2` the text is exactly today's.

**Acceptance Scenarios**:

1. **Given** a file with no bass program on any channel and one low one-voice melodic part, **When** it is opened with
   `program_v2`, **Then** the warning names the part, says no part is a bass by its program under `program_v2`, and says
   the part is imported as the bass by register.
2. **Given** the same file under `program_v1` or `names_v2`, **Then** the warning text is exactly today's: `track '<t>'
   plays one low note at a time, and no track has a bass program; it is imported as the bass`.

### Edge Cases

- **Channel 10 (drums)**: the part on channel 10 stays drums under both readings, and `program_v2` never changes its
  stored program: channel 10 keeps the `program_v1` program, so the drum kit written at export never changes. A register
  guess under `program_v2` never takes the channel 10 part, even when it is the lowest part. The planted case gives
  channel 10 a set-up program (25) that differs from its `program_v1` program (0), so a reading that wrongly included
  channel 10 would be caught.
- **Timpani and percussive programs**: a part whose `program_v2` program is 47 (timpani) or 112 and above (percussive
  sounds and effects) is never taken by the register guess, exactly as today for the same program under `program_v1`.
  This is intended: the file names a non-bass instrument. Planted cases required, one for 47 and one for 112, each with
  that part as the only low one-voice part and no other bass, so that without the fix (program 0) the register guess
  would take it.
- **No program anywhere for a channel**: under `program_v2` the part keeps program 0 and is listed among the tracks
  without a program, as today.
- **Program change only after the part's first note** (for example a pickup note before the bass program): it does not
  set the part's program under `program_v2`; it stays a program change in the part at its own tick, as today. Known limit,
  named for research's Lakh recount.
- **Several program changes at or before the part's first note**: the one in force at the part's first note wins. The
  part's own file track is looked at first (its last change on the part's channel at or before that tick); only when it
  has none, all file tracks on the part's (port, channel) are looked at in merged file order (tick ascending, then file
  track ascending, then event order), the last one at or before the tick winning, so the later one wins at equal ticks.
  A program change at the first note's own tick counts even when it comes after that note-on.
- **One channel played from two file tracks** (two parts on one channel): each part takes the program in force at its
  own first note, its own track first. So a part whose own track sets a program keeps it (track A 33 stays bass, track B
  0 stays piano: case e4), `program_v2` never loses a bass that `program_v1` reads, and a part that starts after another
  track changed the channel's program reads that change (case e10).
- **A set-up track that holds a program change and controllers** (for example volume or pan) on the bass channel becomes
  its own part with no notes, as today; under `program_v1` that part already takes the bass role from its tick-0
  program. Under `program_v2` a part with no notes keeps its `program_v1` program, but a bass role it would get from its
  program becomes `other`, so the part with the notes is the only bass part unless a role mark says otherwise. A role
  mark (MG-1532), and an empty lane's role from its name (MG-3581), still win over this rule. Any role mark in the file
  turns the register guess off for the whole file (as today), so in case e11 (a marked note-less bass part plus a notes
  part on the same channel) `program_v2` gives two bass parts (the marked one and the notes part with program 33) and
  `program_v1` one (the marked part; the notes part keeps program 0 and is not guessed), with no register-guess warning
  under either reading. Several bass parts stay out of scope (see Out of scope). When the part's file track has no name, the part is named after
  its final role (`other`), not after the bass role (`program_v2` only).
- **Ports (MG-3591)**: the same channel number on two MIDI ports is two instruments. `program_v2` groups by (port,
  channel), the port of a file track being its first port meta event, else port 0 (as `sourcePort` today). A set-up
  track's program change applies only to its own port. Known limit: a set-up track without a port meta event (port 0)
  sets nothing for instrument tracks that sit on port 1.
- **Format 0 files**: one track holds every channel; `program_v2` applies per channel in the same way.
- **Role marks** (song marks, MG-1532) still decide a marked part's role under both readings.
- **Empty lanes** (MG-3581) keep their own reading under both readings.
- **The studio window's own import** (`names_v2`) is unchanged by this feature: its fallback stays `program_v1`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The import MUST offer a third role reading, `program_v2`, beside `program_v1` and `names_v2`; the reading
  names are part of the readers' contract and are reported by name (for example in JSON output).
- **FR-002**: Under `program_v2`, each part with notes and not on channel 10 MUST take the program in force at its own
  first note (its earliest note-on with velocity above 0): (1) the last program change on the part's channel in the
  part's own file track whose tick is at or before that note's tick; else (2) the last program change on the part's
  (port, channel) in any file track, in merged file order (tick ascending, then file track ascending, then event order),
  whose tick is at or before that note's tick, so the later one wins at equal ticks; else it keeps program 0.
- **FR-003**: Under `program_v2`, a part's role MUST be inferred from its channel and its program by the same rule as
  today; channel 10 MUST stay drums and MUST keep its `program_v1` program.
- **FR-004**: Under `program_v2`, program changes after the part's first note, and program changes in the part's own
  track after tick 0, MUST stay in the part as program-change events at their own ticks, as under `program_v1`.
- **FR-005**: Under `program_v2`, a part MUST be listed among the tracks without a program only when it takes no program
  from FR-002 and has no program change of its own.
- **FR-006**: Under `program_v1` and `names_v2`, the song and the import report MUST be byte for byte today's for every
  input, warning texts included; every frozen hash and golden that depends on them MUST stay valid. This MUST be shown
  against output pinned from today's build before the change, not by comparing `program_v1` with itself.
- **FR-007**: `program_v1` MUST stay the default for every reader. A reader uses `program_v2` only when its caller names
  it: through the import options, and on the command line through `--role-reading program_v1|program_v2` on
  `midigenesis analyze` and `midigenesis_ws import` (default `program_v1`; any other value is a usage error naming the
  two values). Changing any default is an owner decision, not part of this feature.
- **FR-007a**: Under `program_v2`, the program a part takes MUST become the part's own program (the instrument it is
  stored and exported with), not only the input to its role; channel 10 is excepted (FR-003). The exported file of a
  part that took a program sets that program on its channel before its first note (asserted for causes a and c).
- **FR-007b**: Under `program_v2`, a part with no notes MUST keep its `program_v1` program, and a bass role it would get
  from its program MUST become `other`. A role mark and an empty lane's role from its name still win. When its file
  track has no name, the part MUST be named after its final role.
- **FR-008**: The bass-by-register warning (`import.bass_from_register`) MUST keep its code. Under `program_v1` and
  `names_v2` its text MUST stay exactly today's. Under `program_v2` its text MUST keep the opening words and say that no
  part is a bass by its program under `program_v2`, so the part was taken as the bass by register. That text is owner
  wording (proposed text in the contract).
- **FR-009**: The core MIDI library MUST stay free of Qt and network code (constitution Principle II).
- **FR-010**: The tests for this feature MUST use synthetic MIDI files built in the tests: one per cause (a late program,
  b set-up track, c reset then bass program on one track, d reset and bass program on two set-up tracks at the same tick),
  one with no bass program anywhere, the guard g, and the edge cases above (channel 10 lowest with a set-up program 25
  that differs from its `program_v1` program, timpani 47 and program 112 each as the only low one-voice candidate, shared
  channel with own programs e4, later part on a shared channel e10, set-up track with controllers e5, the same with a
  bass role mark e11 and unnamed e12, two ports, pickup
  note, format 0, a change at the first note's tick after the note-on). Each planted bass part is low and plays one note
  at a time. Each case asserts program and role under `program_v2` and asserts under `program_v1` that the
  part is not a bass by program, so that deleting the fix turns it red.
- **FR-011**: Before the feature joins, a one-off smoke check (not a committed test) MUST open each of the 183 delivered
  factory songs of research list R261 under both readings and compare the per-part roles taken from the import (not the
  name-based roles of analysis) and the metrics. None of these files holds a program change, so the check shows only
  that `program_v2` leaves such files alone; it is not evidence for the reading. Its outputs stay outside the repository;
  only the list's hash, the output hashes and the counts are committed in the feature folder, with every difference
  listed by song id, part and value.
- **FR-012**: The readers' contract (reader list of MG-4177) MUST name `program_v2` and every reader or command that can
  use it.

### Out of scope

- **The CHART does not switch reading in place.** Under `program_v2` research recomputes a candidate profile beside the
  current lock; per decision 271 the candidate replaces the lock only after the section 9 checks and research's damage
  (gameability) check pass. Recorded results keep their lock and reading version. Reason: the lock and every recorded
  score were measured under `program_v1`; switching in place would change recorded numbers without the checks.
- **Research's Lakh recount** under `program_v2` is a hand-off to research once a build drop with this feature exists; it
  is not a task here, and no Lakh file enters the repository or its tests. Together with the planted tests it is the real
  evidence for the reading.
- Choosing among several parts with a bass program (R262: 2-4 bass parts in about 7% of Lakh files): the import keeps
  every such part as bass, as `program_v1` does for tick-0 programs; how metrics treat several bass parts is unchanged.
- Combining track-name roles (`names_v2`) with the file-wide program; changing any reader's default.

### Key Entities

- **Role reading**: the versioned rule by which a part without a role mark gets its role: `program_v1`, `names_v2`, and
  new `program_v2`.
- **Part program (v2)**: per part with notes, not on channel 10, the program in force at the part's own first note, its
  own file track first, then all file tracks on its (port, channel) in merged order; or none.
- **Bass-by-register warning**: the import note that a bass was guessed by register; under `program_v2` it names the rule.
- **Smoke record**: the committed hashes and counts of the one-off 183-song check, with its listed differences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 4 planted causes read as bass with their bass program under `program_v2` (4 of 4), exported with that
  program, and as not a bass by program under `program_v1` (4 of 4); with the fix deleted all 4 fail; guard g fails
  under a reading that ignores the part's own track.
- **SC-002**: Under `program_v1` and `names_v2`, the exported bytes and the whole import report of every planted file
  equal the values pinned from today's build (100%), and 0 golden files or frozen hashes change.
- **SC-003**: Over the 183 factory songs, the number of parts whose import role differs between the readings and the
  number of differing metric values are recorded; expected 0. A role change on a part whose file track name gives a role
  other than drums under the MG-4177 track-name rule (the rule `names_v2` uses: the whole name, trimmed and in any case,
  is a role name, alone or followed by one space, `_` or `-` and 1 to 3 digits; so "Bass 2" counts, "Bassoon",
  "Contrabass" and "Bass Drum" do not) is a failure; every other difference is a listed finding.
- **SC-004**: Every reader in the contract's list still uses the reading the list gives it (100%).
- **SC-005**: Under `program_v2` the register-guess warning names the rule in 100% of cases where it is given; under the
  other readings its text is today's in 100% of cases.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the recommended option, recorded as a reversible lead decision under the standing rule;
items marked (owner) are reported to the owner in the summary. Answers superseded by the J4724 session below are
marked.

- Q: When a channel has several program changes at or before its first note, which one counts: the earliest, or the one
  in force when the first note sounds? → A: (superseded by J4724 H1) The earliest.
- Q: Does `program_v2` change only the part's role, or also the part's stored instrument (its program)? → A: Both: the
  program read becomes the part's program, so the song plays the instrument the file asked for, and the role follows from
  it. Under `program_v1` nothing changes. (Narrowed by J4724 H7 and H8: not on channel 10, not over a part's own tick-0
  program [superseded by report-b N1: a part's own track is read first, at its own first note, so a later own change
  before the first note wins over its tick-0 program, as in cause c], not for parts without notes.)
- Q: Which command-line commands accept the reading flag? → A: The two readers the defect report names: `midigenesis
  analyze` and `midigenesis_ws import`, each with `--role-reading program_v1|program_v2` (default `program_v1`); other
  readers can be added later through the contract's reader list. The flag name is fixed in the contract.
- Q: Does the reworded register-guess warning apply under `program_v1` too? → A: (superseded by J4724 H4) Yes.
- Q: Does the studio window's own import (`names_v2`) move to the file-wide program for parts whose name says nothing?
  → A: No; `names_v2` keeps its `program_v1` fallback in this feature. Combining them is a later id if wanted.

### Session 2026-12-25 (outside judge J4724, research rulings relayed by the lead)

- Q: Which program counts when a channel has several before its first note (H1)? → A: (refined by report-b N1, N2:
  at the part's own first note, own track first) The one in force at the first note: the last change at or before that tick in merged file order across all file tracks; at the same tick the later
  one in merged order wins (ruling R2). FR-002 and the edge cases follow.
- Q: How do the planted tests prove the fix (H2, H3, H10)? → A: Every plant asserts that `program_v1` does not read the
  part as a bass by program; cause c is reset-then-bass on one track, which `program_v1` gets wrong; every planted bass
  part is low and one-voice and the program is asserted, so "no warning" means something; `program_v1` output (export
  bytes and the full import report) is pinned from today's build before the change.
- Q: Does the warning text change under `program_v1` or `names_v2` (H4)? → A: No. Both keep today's exact text; the
  rule-naming text is only under `program_v2`.
- Q: What is the 183-song run worth, and what counts as a failure in it (H5, H6, H13)? → A: A smoke check only: none of
  the 183 files holds a program change, so both readings agree by construction; the real evidence is the planted tests and
  research's Lakh recount. Roles are taken from the import, not from analysis. A role change on a part whose track name
  decides its role is a failure; any other difference is a listed finding.
- Q: What happens on channel 10, to timpani and 112+, on a shared channel, for a set-up track with controllers, and
  across ports (H7, H8, H11, H12)? → A: Channel 10 keeps its `program_v1` program (the conservative choice: the exported
  drum kit never changes) and the register guess never takes it; timpani and 112+ under `program_v2` stay out of the
  register guess as today; [superseded by report-b N1: "a part's own tick-0 program is never
  overridden" no longer holds; the part's own track is read first, at its own first note, so cause c reads 33]; a part with no notes keeps its `program_v1`
  program, and a bass role it would get becomes `other`, so no second bass; `program_v2` groups by (port, channel) using MG-3591's port per file track.

### Session 2026-12-25 (outside judge J4724, second pass report-b, research rulings relayed by the lead)

- Q: Which program does a part take when its own track and other tracks both set its channel before its first note (N1,
  N2)? → A: The program in force at the part's OWN first note: first its own file track (the last change on its channel
  at or before that tick), else all file tracks on its (port, channel) in merged order, the later one winning at equal
  ticks. This replaces the first form of FR-007b (own tick-0 program kept) and refines R2: cause c reads 33, e4 keeps
  each track's own program, and a later part on a shared channel reads the change made before it (e10).
- Q: Does the no-notes rule override a role mark or a name role (N3)? → A: No; it applies only to the role inferred from
  the program. A mark, and an empty lane's role from its name, still win.
- Q: What is a nameless note-less part called (N4)? → A: After its final role (`other`), under `program_v2` only.
- Q: What makes the edge plants meaningful (N5)? → A: e2 and e3 each have one low one-voice part that is the only
  candidate; e1's channel-10 set-up program (25) differs from its `program_v1` program (0); guard g puts the bass track
  before the other track in file order so that only the own-track rule gives 33.
- Q: Which track names make a role change in the smoke check a failure (N6)? → A: Names that give a role other than
  drums under the MG-4177 track-name rule (the `names_v2` rule), not "contains bass".

### Session 2026-12-25 (outside judge J4724, third pass report-c)

- Q: How many bass parts does case e11 give, given that any role mark turns the register guess off (N9)? → A: Two under
  `program_v2` (the marked note-less part and the notes part with program 33), one under `program_v1` (the marked part);
  no register-guess warning under either; the edge case text no longer says "only bass part" without the mark exception.
- Q: Is FR-005's `program_v2` effect asserted (N10)? → A: Yes: cause b's part is listed among the tracks without a
  program under `program_v1` and not under `program_v2` (scenario 2).
- Q: Are the older Clarifications that say a part's own tick-0 program is never overridden still valid (N8)? → A: No;
  both are marked superseded by report-b N1.

## Assumptions

- None of the 183 factory songs holds a program change (judge J4724's parse of all 183 files), so the smoke check cannot
  tell the readings apart; it only checks that `program_v2` leaves such files alone.
- Research's list R261 is read in place outside the repository; it is not copied in.
- The proposed `program_v2` warning text is owner wording; `program_v1` and `names_v2` keep today's text (research ruling).
