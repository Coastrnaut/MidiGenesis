# Feature Specification: NE5' judges a real MG-1134 records folder rightly

**Feature Branch**: `feat/mg-5365-ne5-role-results`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5365 (ledger): NE5' gives a false verdict on some MG-1134 folders: role-result answers, check-built hashes, overlap transforms.
Acceptance AC-1: NE5' judges a real MG-1134 folder rightly in all three cases.

## Background

NE5' is the independent checker that decides Q10 (is every note of a song made by the model, and do the records prove it) from a song's
records folder. It was built on planted folders before MG-1134 wrote real ones. An outside reader compared the two (MG-1149 T033) and found
three gaps. In each one NE5' doesn't refuse the folder. It fails the song falsely:

1. MG-1134 keeps the model's answer as a role-result document. NE5' reads only its own line language, so it rebuilds no note.
2. When a run ends on an accepted draft check, the answer record holds the hash of the draft and the wire record the hash of the model's last
   reply. NE5' wants the two to be equal.
3. The export shortens or moves notes of one pitch that overlap, and names it `smf_overlap_trim` or `smf_overlap_shift`. NE5' doesn't know this
   rule, so the exported note differs from the rebuilt one.

Reading the two public contracts side by side for this spec showed two more differences that spoil the verdict in the same way:

4. A note that repeats a note of a delivered tool result is `model_selected_tool` in MG-1134. In a role-result answer nothing marks such a note,
   so NE5' has to find it itself.
5. MG-1134's windows are one track by some bars (`piano@1-8`, `bass@1-8`), so two windows can cover the same ticks. NE5' finds a note's window
   by its tick alone and takes the first one. After a record fault in one window it then judges the wrong notes.

Ruling 385 keeps NE5' off real folders until this is closed.

## Clarifications

### Session 2026-12-30

Autonomous run: each answer is the recommended default, a reversible lead decision.

- Q: Are gaps 4 and 5 in scope? → A: Yes. AC-1 asks for a right verdict on a real folder, and without them the verdict stays wrong for a run with
  tools and for a run with a record fault.
- Q: The Q10 rule file is fixed by its hash and doesn't name the overlap rule. May NE5' apply it? → A: Yes, as a declared export rule of section 4(2),
  like tick rounding: it is stated in public (MG-1038 FR-001), it is the same for every song and it has nothing to do with the model. The rule file isn't
  changed. This is a reading of the rule, so research confirms it before the first real folder is judged (Assumptions).
- Q: Which origin does a shortened or moved note have? → A: The one it had before. An export rule is no expansion. MG-1134 writes it the same way.
- Q: When is the overlap rule applied? → A: Only for folders whose answers are role-result documents. The 45 planted cases of MG-1149 stay as they are, also
  the ones with identical notes.
- Q: May NE5' take the shift from the sidecar? → A: No. The sidecar is what is checked. NE5' works the rule out itself.
- Q: What proves a check-built answer? → A: The bytes have the hash of the answer record, the request ended well and has a reply hash, the record names
  the check it came from (`from_check`), and a current `window_check_draft` receipt of that window exists. If one is missing it stays a record fault.
- Q: What if the answer names a track the song doesn't have? → A: The model can be told a stand-in for the track's name. A window has one track, so such a note
  counts for that track. The comparison with the exported file still catches a wrong one.
- Q: What about `remove` and `modify` in an answer? → A: They need notes that the records don't hold. NE5' rebuilds nothing from them, and an exported
  note that comes from one stays unattributed.
- Q: A window whose every answer was refused has no accepted answer. NE5' calls that a record fault of the instrument. Is that changed here? → A: No. Q10 is 0 either
  way; only the cause class is in question, and the rule file decides it. It is handed to research as a question (Out of Scope).
- Q: Who writes the expected values? → A: The author of the test by hand from the public rules, before the code. The author had read the product's overlap code
  earlier the same day for another feature. PROTOCOL.md says so, and another reader works the overlap values out again before the pass is recorded.

## User Scenarios & Testing *(mandatory)*

The user is the research lead, who needs a verdict that can be trusted on a paid song.

### User Story 1 - A song from role-result answers is rebuilt (Priority: P1)

NE5' reads a records folder whose answers are role-result documents and finds every note.

**Why this priority**: today every such song fails.

**Independent Test**: a synthetic folder with hand-typed answers, records and file bytes; the verdict is compared with a hand-written line.

**Acceptance Scenarios**:

1. **Given** a true folder with role-result answers, one of them inside a code fence, **When** it is judged, **Then** Q10 is 1 and the cause is `none`.
2. **Given** the same folder with one exported note that no answer holds, **When** it is judged, **Then** Q10 is 0 and the cause is `model`.
3. **Given** a run with tools whose answer repeats a note of two delivered results of that window, **When** it is judged, **Then** the note is
   `model_selected_tool` with the later result as its cause, and Q10 is 1.
4. **Given** an answer that changes a note by its id, **When** the changed note is exported, **Then** it is unattributed and Q10 is 0.

### User Story 2 - A check-built answer is not a false record (Priority: P1)

NE5' accepts the two different hashes of a check-built answer when the records prove the check.

**Why this priority**: every window of a run with accept-on-check would fail.

**Independent Test**: the same folder with a check-built answer, and three folders with one planted fault each.

**Acceptance Scenarios**:

1. **Given** an answer with source `check` whose hash differs from the wire record, **When** it is judged, **Then** Q10 is 1.
2. **Given** the same answer whose bytes were changed after the record, **When** it is judged, **Then** Q10 is 0 and the cause is `instrument`.
3. **Given** the same folder without a check receipt for that window, **When** it is judged, **Then** Q10 is 0 and the cause is `instrument`.
4. **Given** an answer with source `provider` whose hash differs from the wire record, **When** it is judged, **Then** Q10 is 0 and the cause is
   `instrument`, as today.

### User Story 3 - The export's overlap rule is known (Priority: P1)

NE5' works out the shortened and moved notes itself and compares them with the exported file and the sidecar.

**Why this priority**: overlapping notes of one pitch are common, and one is enough to fail a song.

**Independent Test**: a folder with an overlap, two notes with one start, a chain of three, two notes that only touch and an overlap across two windows.

**Acceptance Scenarios**:

1. **Given** that folder, exported by the rule, **When** it is judged, **Then** Q10 is 1.
2. **Given** the same folder with one end a tick off the rule, **When** it is judged, **Then** Q10 is 0, the cause is `model` and the flag names the exporter.
3. **Given** the same folder whose sidecar leaves a transform out, **When** it is judged, **Then** Q10 is 0 and the cause is `instrument`.
4. **Given** a model note shortened by an engine note of an offline window, **When** it is judged, **Then** only the engine note fails; the model's note
   has its origin.

### User Story 4 - A record fault stays in its own window (Priority: P2)

A window with a record fault is set aside alone, also when another window covers the same bars.

**Why this priority**: it decides who caused the failure, and only after a fault.

**Independent Test**: two windows over the same bars, one without its wire record.

**Acceptance Scenarios**:

1. **Given** the bass window without its wire record, **When** the song is judged, **Then** the one failure is that record, the cause is `instrument`, and the
   piano's notes are still compared.
2. **Given** a set-aside window whose first note shortens a note of the window before, **When** the song is judged, **Then** the shortened note doesn't fail.

### Edge Cases

- Text around the document: the first JSON object in the text counts. If it has no `patch`, nothing is rebuilt.
- A cut-off document, or one nested deeper than 32 levels: nothing is rebuilt from it.
- An entry with a value out of range or a missing number: that entry is not rebuilt.
- An answer for the P+ arm: no note is `model_selected_tool`, and a check-built answer is a record fault, because P+ has no tools.
- A tool result of a rejected attempt (`stale`) or of another window is never a cause.
- Three notes with one start and pitch: each but the last takes one tick, and the next starts one tick after it.
- Arm names other than `GEN` and `P+` stay refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: NE5' MUST read the added notes of a role-result answer (format 1 or 2, with or without a fence or text around it) with its own reader.
- **FR-002**: Any part of such an answer that NE5' can't rebuild MUST give no note. It MUST NOT be guessed.
- **FR-003**: A rebuilt note that equals a note of a delivered, current result of the same window, song and arm MUST be `model_selected_tool` with the latest such
  result as its cause, except in arm P+.
- **FR-004**: An answer with source `check` MUST pass the record check when the four proofs of the Clarifications hold, and fail it when one is missing. The check of
  every other answer MUST NOT change.
- **FR-005**: For a folder with role-result answers NE5' MUST apply the overlap rule of MG-1038 FR-001 per track and pitch before the comparison, over the model's
  notes, the offline windows' notes and the exported notes of set-aside windows, and MUST expect the transform names in the sidecar's chain.
- **FR-006**: The overlap rule MUST NOT change a note's origin or cause.
- **FR-007**: A window that names its track (`key`) MUST hold only notes of that track.
- **FR-008**: The 45 planted cases, their expectation file, the rule file and the case file MUST stay byte for byte, with the same verdicts, and the version check MUST
  work as before.
- **FR-009**: NE5' MUST stay independent: no product code, header or link, and no expected value from product output. What the author has read MUST be stated.
- **FR-010**: MG-1149's input contract MUST list how MG-1134's fields map, with the limits that remain.

### Key Entities

- **Role-result answer**: a document with a patch: notes to add (track, pitch, start, duration, velocity), and notes to remove or change by id.
- **Check-built answer**: an answer taken from a draft that the model gave to the check tool.
- **Overlap rule**: the export's treatment of two notes of one pitch on one track that overlap.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every synthetic folder gets its hand-written verdict, cause, flags, origin counts and failures: 100%.
- **SC-002**: Of the true folders 0 fail; of the folders with a planted fault 0 pass.
- **SC-003**: The 54 rows of MG-1149 still match, and its planted swap file still gives exactly 2 mismatches.
- **SC-004**: Two runs on one folder give identical reports.

## Assumptions

- Ticks in an answer are absolute song ticks, as MG-362 states.
- Research confirms the reading of rule section 4(2) before NE5' judges a real folder. Ruling 385 holds until then. If research says no, the overlap step goes out
  and the export has to avoid overlaps.
- MG-1038's text leaves three small points open; NE5' takes: a note that starts at the tick where the shortened note ends is moved too, to one tick
  after it (the export does this, and MG-1038 says that its rule is what the export does today); a moved note whose own end is passed lasts one
  tick; a note moved and then shortened names `smf_overlap_shift` before `smf_overlap_trim`.
- The accepted draft itself isn't in the wire record. That it is the draft the model sent rests on the answer record and the receipt.
- The answers of the GEN route are read only as far as they are role-result documents or NE5' lines.
- No real folder, no live AI and no song of a person is used here. So AC-1 is met on synthetic folders that follow MG-1134's contract; the first real folder is judged
  only when ruling 385 is lifted.

## Out of Scope

Changes to MG-1134's records, to the rule file or to the arm names. A run on a real folder. The cause class of a window whose every answer was
refused.
