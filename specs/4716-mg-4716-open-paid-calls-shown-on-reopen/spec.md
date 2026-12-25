# Feature Specification: Open paid Claude API calls are shown when the studio reopens

**Feature Branch**: `spec/high-4716-4717` (ledger id MG-4716, spec folder `specs/4716-mg-4716-open-paid-calls-shown-on-reopen`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4716 (reserve; HIGH MONEY and LOST WORK, second-read sheet 47, MG-3655; allocation note
`C:/GIT/MidiGenesis-tmp/alloc-after-q.md:1031`). Show an uncertain paid call at reopen and never resend it; wire the arm
pooling check into the record readers; give each project its own budget journal, keeping the old shared one.

## Background (facts at main b75329331c)

- The Claude API verb route (MG-3655) writes an `open` line to `claude-api/projects/<project key>/calls.jsonl` before each
  send and a `close` line after it (`src/ai/api_verb_route.cpp:359-377` open line, `:471` close line, schema `mg.studio_api_call/1`,
  `include/midigenesis/ai/api_verb_route.h:28`). A crash between the two leaves an open line: a paid request whose outcome
  is unknown and whose reservation stays held (MG-3655 FR-007).
- `openCalls(folder)` (`src/ai/api_verb_route.cpp:117-138`, declared `include/midigenesis/ai/api_verb_route.h:80-90`) lists
  those open lines, but only tests call it (`tests/ai/budget/api_verb_route_check.cpp:171, 297, 307, 367`;
  `tests/gui/test_api_verb_route.cpp:204`). The studio builds the route only when a verb is used
  (`src/gui/ai_connection.cpp:1225-1252`), and the song-open path recovers only the studio's own provider ledger
  (`src/gui/document.cpp:1625-1634`, MG-833), not `claude-api/`. So the person is never told, which breaks MG-3655 FR-009
  ("Opening a record folder MUST report every open record without a closing line as uncertain",
  `specs/3655-mg-3655-factory-api-route/spec.md:180-181`).
- `checkArmsNotPooled` (`src/ai/api_verb_route.cpp:94-108`) refuses records of different arms (`gen.arms_mixed`), but only
  tests call it (`tests/ai/budget/api_verb_route_check.cpp:513-516`), against MG-3655 FR-010 (`spec.md:182-183`).
- The budget journal is one file for every project, `claude-api/budget-journal.jsonl` (`src/ai/api_verb_route.cpp:333`),
  against MG-3655 FR-012 ("per project", `spec.md:186-187`). The cost limit is applied against that shared journal
  (`:340`, `reserveAndDispatch(kPot, worst, stamp, o_.capMicros, id)`), so today the limit is studio-wide.
- A song with no project id uses the key of "studio-song" (`src/gui/api_verb_transport.cpp:41-44`).
- The earlier-sends list of MG-4303 (`src/workspace/private_present.cpp:155-180`) reads the studio audit and the Claude Code
  calls but not the API route's calls (noted for the lead; see Assumptions).

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (lead decision, reversible), the conservative option on
money. Questions 1 and 2 are the owner decisions OD-1 and OD-2; both are decided with their defaults below (lead decision at
the outside review, 2026-12-25, reversible; the owner may change either).

- Q: Once each project has its own journal, does the cost limit apply per project or to all projects together? → A: To all
  projects together, as today (the shared journal made it studio-wide): the limit check adds what every project journal and the
  shared journal hold and spent. A per-project limit could multiply what can be spent by the number of songs. OD-1, decided with this conservative default.
- Q: How is the notice shown, and does it block new requests? → A: A message box when the song has finished opening, before the
  AI panels take input, listing the open calls; it has one button ("OK"). It does not block new requests after it is closed:
  the route's existing rules (consent, preview, limit counting the held amounts) still apply. Its text is owner wording
  (OD-2, decided with the default text of contracts/reopen-notice-and-journals.md). Settling or abandoning a call is MG-4666's door, not this notice's.
- Q: Which readers count as reading records "as one set"? → A: Any product reader that counts, sums, compares or exports
  studio call records of more than one file, route or arm together. A list that shows each record with its own route label is
  not pooling. The plan names each reader and its decision.
- Q: How are the entries of the shared journal split between projects? → A: They are not split or copied. The shared file is
  kept as it is and read only; its held reservations count against the limit until settled; new reservations go to the project
  journal. Settling a held shared reservation is MG-4666's write (its settling door, through `journalPathFor`): it writes the
  settlement to the shared journal, the one place that reservation lives, and that is the only write to it after migration.
  This feature writes nothing to the shared journal.
- Q: Does the notice also appear for songs opened read-only, and for the "studio-song" key of a song without a project id?
  → A: Yes to both; read-only opening writes nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unanswered paid request is shown when the song reopens (Priority: P1)

The studio closed (crash, power loss, killed) while a Claude API request for a song was on its way. When the person opens
that song again, the studio tells them, before any AI action, that this request has no known outcome, that it may have been
charged, that its reserved amount is still counted against the cost limit, and that it was not sent again. Nothing is sent.

**Why this priority**: money and lost work. An unseen uncertain request hides a possible charge and a possibly lost answer.

**Independent Test**: plant an open call record for a song's project key, start the studio offscreen with that song, and
check the notice text and that the scripted provider received zero requests.

**Acceptance Scenarios**:

1. **Given** one open call record (model, key label, time) for the song's project, **When** the studio opens the song,
   **Then** a notice names the request (time, model, key label, reserved amount) and says it was not resent, and the
   provider counts 0 requests.
2. **Given** open records for two other projects only, **When** the song opens, **Then** no notice about them appears for
   this song.
3. **Given** an open record, **When** the person dismisses the notice and reopens the song, **Then** the notice appears again
   (the record is still open); it disappears only when the call is closed by a later answer or an explicit step of the person
   (MG-4666's door), never by itself.
4. **Given** an open record and a read-only opening of the song, **When** the song opens, **Then** the notice is shown and
   nothing is written.

---

### User Story 2 - Records of different routes are never read as one set (Priority: P2)

A person or a report reads studio call records. When records of the API route and of the Claude Code route (or two API arms)
would be read as one set, the reader refuses with `gen.arms_mixed` and names the arms, instead of counting them together.

**Why this priority**: pooled records give wrong totals and wrong experiment results (MG-3655 FR-010).

**Independent Test**: plant one API and one Claude Code call record in the place a reader reads as one set; the reader refuses
with `gen.arms_mixed`; with one arm it reads as today.

**Acceptance Scenarios**:

1. **Given** mixed records, **When** a pooling reader reads them, **Then** it refuses with `gen.arms_mixed` naming both arms.
2. **Given** records of one arm, **When** the same reader reads them, **Then** its output is unchanged.

---

### User Story 3 - Each project has its own budget journal; the old one is kept (Priority: P2)

Each song project keeps its own budget journal beside its call records. The old shared journal is never deleted or rewritten;
reservations it still holds keep counting against the cost limit until they are settled.

**Why this priority**: MG-3655 FR-012; a shared journal mixes projects' money records.

**Independent Test**: start from a planted shared journal with one settled and one held reservation; send once for project A
with the mock; check that A's own journal holds the new reservation, the shared file's bytes are unchanged, and the cost limit
check counted the held amount.

**Acceptance Scenarios**:

1. **Given** a shared journal from an earlier version, **When** the route first books for a project, **Then** a journal is
   created in that project's folder, and the shared file is byte-identical afterwards.
2. **Given** a held reservation in the shared journal, **When** a new request would pass the cost limit only without it,
   **Then** the request is refused before any send.
3. **Given** two projects, **When** each sends once, **Then** each project's journal holds only its own reservation.

### Edge Cases

- A torn last line in `calls.jsonl` is skipped, never repaired (as `readLines`, `api_verb_route.cpp:35-46`); the notice
  counts only readable open lines and, when any line could not be read, adds the one sentence "Some lines could not be read."
  with no time (an unreadable line has no readable time or model). The notice is shown for that sentence alone too.
- More than 20 open calls: the notice lists the 20 oldest and says how many more.
- The claude-api folder can't be read: the notice says that the record of earlier Claude API requests can't be read; nothing
  is sent.
- A song without a project id ("studio-song" key): its open calls are shown when such a song opens.
- Mock calls (`mock: true` on the open line) are named as mock and carry no cost.
- The person never used the API route: no folder, no notice, no file created.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the studio opens a song (writable or read-only), it MUST read the open call records of that song's project
  under `claude-api/projects/<project key>/` and, if there is at least one, show one modal notice once the song has finished
  opening, before the AI panels take input. This holds on both opening paths: a workspace song and a plain song file (the
  "studio-song" key).
- **FR-002**: The notice MUST name, per open call, the open time (UTC, to the minute), the model, the key label and the
  reserved amount (the open line's worst case, in USD with 4 decimals; "reserved amount unknown" when the line has none, never
  0), and a mock label for mock calls, and MUST
  say that the outcome is unknown, that it may have been charged, that the amount stays counted against the cost limit and
  that nothing was or will be sent again by itself. Its words are owner wording.
- **FR-003**: Opening a song, showing the notice and dismissing it MUST send nothing, book nothing and write nothing to the
  call records or journals.
- **FR-004**: The notice MUST appear at every opening while the record stays open; only a closing line (a late answer
  recorded by the route, or the person's explicit step through MG-4666) removes it.
- **FR-005**: Every product reader that counts, sums, compares or exports studio call records of more than one file, route or
  arm together MUST run the arm pooling check first and refuse with `gen.arms_mixed`, naming the arms, when they differ. A list
  that shows each record with its own route label is not pooling. The plan lists the readers and the decision for each.
- **FR-006**: Each project MUST have its own budget journal in its `claude-api/projects/<project key>/` folder; new
  reservations are booked there.
- **FR-007**: The shared journal `claude-api/budget-journal.jsonl` MUST never be deleted, moved, split or copied, and gets
  no new reservation, and this feature writes nothing to it. Its held reservations MUST keep counting against the cost limit
  until settled. Settling one of them is MG-4666's write (its settling door): the settlement goes to the shared journal, the
  one journal that holds that reservation, and that is the only write to it after migration. The open line MUST record which
  journal holds its reservation (absent field = the shared journal), so that the settlement reaches that file.
- **FR-008**: The cost limit MUST keep its present scope: it covers the sum of what every project journal and the shared
  journal hold and spent (settled + held + reserved of each), so moving to per-project journals never raises what can be
  spent. The sum and the reservation happen under one studio-wide lock, so two studio windows cannot both use the same room.
  A send is refused before its open line, with nothing sent, when the request does not fit the room (`journal.over_pot`),
  when any journal in the sum cannot be read (`route.api.limit_unreadable`; an unreadable journal never counts as zero) or
  when the lock cannot be taken in time (`journal.lock_timeout`). A journal that does not exist yet counts as zero.
- **FR-009**: No change may resend, settle or close an open call by itself (MG-3655 FR-007, constitution III).
- **FR-010**: Tests MUST use the scripted mock provider only and make no outbound connection; the studio runs offscreen.

### Key Entities

- **Open call**: an `open` line with no `close` line: id, call number, project key, model, key label, open time, reserved
  amount, mock flag.
- **Project journal**: the budget journal of one project's folder.
- **Shared journal**: the earlier `claude-api/budget-journal.jsonl`, kept unchanged.
- **Notice**: the reopen message listing the open calls of the song being opened.

## Success Criteria *(mandatory)*

- **SC-001**: With one planted open call, the reopened song shows 1 notice naming that call, the scripted mock provider counts
  0 requests, `calls.jsonl` and every journal are byte-identical before and after, and no file or folder is created.
- **SC-002**: With 0 open calls for the song, 0 notices are shown and 0 files are created.
- **SC-003**: 100% of the listed pooling readers refuse a planted mixed set with `gen.arms_mixed`.
- **SC-004**: After migration the shared journal is byte-identical (same bytes before and after) and no `.quarantine` file
  appears beside it; a request that only the held shared amount pushes over the limit is refused with 0 sends.

## Assumptions

- The person's way to settle or abandon an open call (Retry/Abandon), the status indicator "N requests with no known outcome,
  not resent" and the durable receipts of single sends belong to MG-4666; this feature shows the API route's open calls and
  feeds their count to that indicator when it exists. MG-4667 owns the lost-save and receipt-landing wiring at reopen; the
  notice is shown in the same opening step and must not hide its messages. MG-4710 owns per-role call budgets and is unaffected.
- Lost work: the answer of an open call is not in the call records, so this feature cannot recover
  it; the notice says only that the outcome is unknown. Getting the work back means a new request through MG-4666's door,
  which the person starts.
- The earlier-sends list of MG-4303 FR-030 does not list API route calls (`src/workspace/private_present.cpp:155-180`); this is
  reported to the lead as a finding for the MG-4303 follow-up, not fixed here.
