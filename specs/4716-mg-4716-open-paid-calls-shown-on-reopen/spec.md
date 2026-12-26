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
- The AI panel sends with the project id of its song's workspace service (`src/gui/ai_verb_panel.cpp:628`, `song_` always
  set); only when that id is empty does the transport use the key "studio-song" (`src/gui/api_verb_transport.cpp:41-44`). That
  song is the document's, except in the new-song window, whose song lives only in memory under its own new id
  (`src/gui/ai_new_song_window.cpp:42`); once the studio stops, no opening reads that id again (sixth revision, ruling 450).
- `send` settles the journal (`src/ai/api_verb_route.cpp:467` at b2732d09d5) before it appends the close line (`:489`), and a
  failed close append is ignored, so an open line can stand behind a reservation that is already settled. A person's resend
  through MG-1364 writes a `resend` line naming the original call but never closes the original open line. A cancel and
  failures mapped to `Uncertain` (for example HTTP 500) are closed with the reservation still held.
- Only the studio GUI builds the route (`src/gui/ai_connection.cpp`); no factory caller of the route exists in `src/`, `tools/`
  or `include/` (J4716 re-check, 2026-12-25). `tools/` (mg_evidence) has no reader of `calls.jsonl`.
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

### Session 2026-12-25 (revision after the outside judge J4716)

Autonomous run, each answer the documented conservative default (lead decision, reversible). Source: research's judge report
`C:/GIT/MidiGenesis-tmp/research-r/J4716/report.md` (NOT READY at b2732d09d5; B1-B3, H4-H11).

- Q: At which song-opening steps is the notice shown, and which project key does it read? → A: At the shared after-open step
  that every workspace door takes (`afterSongAttached`, MG-4350, including the New Song ways through `workspaceAttached`) and at
  the `.mgproj` open (`openProject`: File > Open and the library); never at MIDI import, which opens no song. The key is derived
  exactly as the AI panel derives it when it sends: the document's workspace service id, and "studio-song" only when that id is
  empty (J4716 B1).
- Q: What does a window that asks no questions (no recovery prompt, for example the smoke test) show instead of the message
  box? → A: The status line with the count, as the kept-edits rule of that window does;
  it never opens a modal box (J4716 H4).
- Q: How are open lines described whose reservation is already settled (a failed close, or a stop between settling and
  closing) and open lines the person already sent again? → A: The reader looks up each open line's reservation in the journal
  that holds it, read without writing. A settled one is listed in its own group, "answered and booked, but its record was not
  closed", and does not count as held. One with a `resend` line is listed as "sent again by you" with the resend's time. Only
  the remaining lines get the "the studio closed while ... being sent" and "still counts against your cost limit" wording.
  Nothing else closes a record: no late answer is ever recorded after a stop (J4716 B3, H5).
- Q: How does the notice word mock calls? → A: A mock call's line says "mock, never charged", and "They may have been charged"
  is said only of the calls that are not mock; when every listed call is a mock the charge sentence is left out (J4716 H8).
- Q: Which neighbours are out of this feature's scope? → A: (a) Closed calls whose outcome is unknown (cancelled, HTTP 500
  mapped to unknown) stay with MG-4666's indicator; this notice lists open lines only. (b) FR-005's pooling check is wired into
  the one product reader of studio call records, Proof D; `tools/` has none. (c) Decision 201: no factory caller of the route
  exists, so an approved factory plan's caps are unaffected; any later factory caller of this route shares the studio-wide
  limit of FR-008. (d) An older studio binary running at the same time books in the shared journal without the limit lock;
  accepted and named, not prevented (J4716 H6, H10, H11, decision 201).

### Session 2026-12-25 (second revision, after research's re-check J4716b)

Source: `C:/GIT/MidiGenesis-tmp/research-r/J4716/report-b.md` (B1, B2 closed; N1 blocking). Autonomous defaults, reversible
lead decisions; they replace the third and fourth answers of the session above where they differ.

- Q: Which journal state decides how an open line is worded? → A: The state of the line's `reservation` read from its journal
  by the journal's own per-reservation reader (no lock, no write): reserved or dispatched → **held** ("the studio closed while
  ... being sent"); uncertain → **no known outcome** ("ended with no known outcome, record not closed"), amount still counted;
  charged → **answered and booked**, no amount held; rate limited, spend refused or not sent → **ended without a charge**, no
  amount held; not found → not in the spending record, journal can't be read → spending record can't be read (third
  revision below). A settle line alone never means "booked" (J4716b N1).
- Q: How is a call the person already sent again shown? → A: It stays in the group its own state gives and keeps its reserved
  amount and the "still counts" sentence when held or of no known outcome; its line adds "sent again by you <time>". Group
  sentences say "The studio did not send them again", which stays true for it (J4716b H5).
- Q: Does a normal `--workspace` start ask questions? → A: Yes; it is not a no-question window and shows the message box like
  every other door. Only a window built without the recovery prompt (the smoke test) asks no questions (J4716b H4).
- Q: What does the no-question window's status line show and count? → A: It counts only calls with an unknown outcome (held
  plus no known outcome; booked and no-charge calls excluded): "%n Claude API request(s) with no known outcome for this song;
  see the record before sending again." With 0 such calls it shows "The record of earlier Claude API requests can't be read."
  or "Some lines of the Claude API record could not be read." when that applies, and nothing otherwise. It is added after the
  status message already shown (kept edits, MG-4667's messages), never in place of it. The count given to MG-4666's indicator
  is the same number (J4716b N3).
- Q: How long is the studio-wide cost limit lock held, and in which order are the notice's lines listed? → A: The lock is held
  from the sum until the reservation line is written and released before the provider send. The notice lists the groups in the
  order held, no known outcome, answered and booked, ended without a charge, newest first within each. Every group that has calls MUST be named with its sentence; at most 20 calls are listed in all,
  the newest first, and a group with more says "and N older ones" (J4716b N2, N5; RECHECK c 4).

### Session 2026-12-25 (third revision, after research's JPEND G-code and the lead's ruling 329)

Source: `C:/GIT/MidiGenesis-tmp/research-r/JPEND/G-code.md`; the lead's ruling 329 (reversible). The owner's wording stays
where it is true; these answers replace the earlier ones where they differ.

- Q: What does the notice say about a call that may still be running in another studio window? → A: Replaced by the fourth
  revision below (ruling 377): one held sentence for every window, no flag.
- Q: How is a call worded whose reservation is in no journal (the journal file is missing or has no such entry)? → A: Its own
  group, **not in the spending record**: listed as possibly charged, with "Their cost isn't in the spending record, so it isn't
  counted against your cost limit." (the ruling's sentence in the plural; reworded in the fourth revision below); no reserved
  amount on its lines.
- Q: How is a call worded whose journal can't be read, and what counts as unreadable? → A: Its own group, **spending record
  can't be read** (its sentence is the fifth revision's). A journal whose existence check
  itself fails (for example a folder without access rights) is unreadable, never "missing", in the notice and in the cost
  limit sum (FR-008).
- Q: What is the notice's title? → A: "Claude API requests whose record wasn't closed", for every notice.
- Q: When is a call marked "sent again by you"? → A: Only when the open line of the new call that a `resend` line names exists
  in the record; a resend whose open line was never written marks nothing. (Calls not in the spending record and calls whose
  record can't be read count among those with an unknown outcome, in the status line and for MG-4666.)

### Session 2026-12-26 (fourth revision, after research's RECHECK and the lead's ruling 377)

Source: `C:/GIT/MidiGenesis-tmp/research-r/RECHECK/MG-4716.md`; the lead's ruling 377 (reversible; the held sentence goes on
the owner's list). These answers replace the earlier ones where they differ.

- Q: What does the held group say, given that a read-only window can mean another window, a recovery choice after a crash or a
  damaged song? → A: One sentence for every window, with no flag: "These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, they may still be running in this or another window, or their end couldn't be saved."
  Then the charge sentence (non-mock only), "Their reserved amount still counts against your cost limit." and "The studio did
  not send them again and will not send them again by itself." A running request is never called lost, and no other window
  is claimed.
- Q: How is a call not in the spending record worded, given that a new cost record (MG-4833) books earlier calls at their
  worst case? → A: replaced in the fifth revision (see there).
- Q: Who names and refuses a missing calls.jsonl beside a song's spending record? → A: MG-4776 (ruling 367): it makes an empty
  record before a song's first reservation, refuses the song's sends with `route.api.record_missing` and names the missing file
  in this notice. MG-4716 adds no second sentence for it.
- Q: Can MG-4716 join main without MG-4776? → A: No. Two windows can take the same call number until the call number is
  taken and the open line written under the limit lock, and a cut-off line can swallow the next open line; MG-4776 holds both
  fixes. MG-4716 joins only together with MG-4776, from the joint branch.
- Q: What is said when the spending record has a damaged line, and what does "can't be read" stop? → A: An open call whose
  reservation isn't found in a journal with a damaged line goes in its own group, **entry can't be read**: "These requests'
  entries in the spending record can't be read." then the charge sentence and "An amount may still count against your cost
  limit." (its entry may be the damaged line). The can't-be-read group names the file and stops only the AI verbs' Claude API
  sends: "The spending record (`<file relative to claude-api>`) can't be read. No request is sent through the Claude API from
  the AI verbs until it can." (RECHECK small 1 and 2, lead's order.)
- Q: Which journal entry belongs to an open call, what does the not-in-record group say, what if calls.jsonl is gone and the
  cost record can't be read, and which calls are listed past 20? → A: (RECHECK c, lead's order) A reservation belongs to a
  call only when it also names that call's request (a block's entry, not named "api-call-N", by its id alone). Not in the
  record: "The spending record has no entry of their own for them, so their cost may not count against your cost limit."
  (lead wording for the owner's list; true with and without MG-4833). calls.jsonl gone and the cost record damaged or
  unreadable: "This song's record of Claude API requests is missing, and the record of its costs is damaged or can't be
  read, so earlier requests can't be checked." and the send is refused with route.api.record_missing. Past 20: the newest 20
  are listed, every group keeps its sentence and says "and N older ones". Until MG-4833 is in, a song whose spending record
  has vanished starts a new one at 0, and paid sends go on (Assumption).

### Session 2026-12-26 (fifth revision, after RECHECK c and d, T065 and the judge's 4716.md)

Source: `C:/GIT/MidiGenesis-tmp/research-r/RECHECK/MG-4716-c.md`, `MG-4716-d.md`,
`C:/GIT/MidiGenesis-tmp/judge-uncertain/4716.md`; the lead's orders (reversible; the sentences are lead wording for the
owner's list). These answers replace the earlier ones where they differ.

- Q: Which sentences does each group carry beyond its first? → A: Held: the first sentence names this or another window and an
  end that couldn't be saved (RECHECK c 5). Not in the spending record, entry can't be read and spending record can't be read:
  each listed line adds ", highest possible cost X USD" when the open line has a worst case (c 7). Can't be read adds "Close
  other programs that use it, or put it back from a backup." (c 9). Answered and booked adds "Their cost counts against your
  cost limit." when one of its calls is not a mock (c 11).
- Q: What happens to an open line whose `journal` value is unknown? → A: It is "entry can't be read" (where its entry is can't be
  told, so an amount may still count), never held or left out (RECHECK f 3, replacing c 10).
- Q: What does the missing-record message say when the cost record is damaged or can't be read? → A: "This song's record of
  Claude API requests is missing, and the record of its costs is damaged or can't be read, so earlier requests can't be
  checked. No request for this song is sent through the Claude API from the AI verbs until you put the file back or make an empty one. The
  missing file is FILE. Put it back from a backup. If you have none, look in your Claude account for earlier requests, then
  make an empty file with this name. The record of its costs is budget-journal.jsonl in the same folder; if it can't be read,
  put it back from a backup too. An older copy leaves out later costs; compare it with your Claude account. Once it can be read, the studio can send again, and it no longer lists the earlier
  requests." With a readable cost record the way on ends ": the studio can send again, and it no longer lists the earlier
  requests." (c 3, c 8, d 3).
- Q: What if calls.jsonl is an older copy, or an open line was lost, while the song's spending record still holds amounts? →
  A: Requests the song's spending record holds as reserved, dispatched or uncertain under an "api-call-N" name that no open
  line lists are counted in the notice: "The spending record holds amounts for N request(s) that this record doesn't list. They may have been
  sent. Check your Claude account." (replaced: see the contract's unlisted wording, RECHECK f 2) They count in the status-line number, and their numbers are never given again (T065, c 6).
- Q: Is the limit lock one lock for two spellings of one folder? → A: Yes: its name ignores letter case, as the record lock's
  does (c 12, research small 6).

### Session 2026-12-26 (sixth revision, after the independent reader's judge-4716-4776.md and rulings 450, 451)

Source: `C:/GIT/MidiGenesis-tmp/judge-4716-4776.md` (faults 1, 2 and 4); the lead's rulings 450 and 451 (the new sentences
are lead wording for the owner's list). These answers replace the earlier ones where they differ.

- Q: What happens to a paid request sent from the new-song window (the song only in memory) when the studio stops before it
  ends? → A: Its open line carries the mark `no_stored_song`. Every opening of any song (a stored song, New Song, a read-only
  opening, a `.mgproj`) lists the open calls with that mark from every project folder, in the same notice and groups, each line
  ending ", for a new song that wasn't stored" (owner's list), until the person settles them. They count in the status-line
  number; nothing sends them again by itself (ruling 450).
- Q: Can opening a song fail on a folder whose real path can't be resolved? → A: No: the name of a journal in the notice is
  made from the paths alone, never by reading the disk, and a journal outside the folder is named in full (reader 4).
- Q: Does an empty call record let a song send while its cost record is damaged? → A: No: an empty `calls.jsonl` beside a
  damaged or unreadable budget journal refuses the send with `route.api.record_missing` and its own sentence (owner's list):
  the cost record must be put back too (ruling 451, MG-4776 FR-016).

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
   (the record is still open); it disappears only when the call is closed by an explicit step of the person (MG-4666's door),
   never by itself.
4. **Given** an open record and a read-only opening of the song, **When** the song opens, **Then** the notice is shown and
   nothing is written.
5. **Given** a real send through the route whose close line failed to append, **When** the song is reopened, **Then** the call
   is listed as answered and booked with its record not closed, with no "still counts against your cost limit" sentence for it.
6. **Given** an open record, **When** the song is opened by File > Open of a `.mgproj` or by New Song in a window that asks no
   questions, **Then** the notice (or, in that window, the status-line count) appears for the key the AI panel would send with.
7. **Given** a song whose spending record holds an uncertain amount for a request that its calls.jsonl doesn't list (an older
   copy was put back), **When** the song opens, **Then** the notice says "The spending record holds an amount for 1 request
   that this song's record of Claude API requests doesn't list. It may have been sent, and its amount still counts against your
   cost limit. The studio will not send it again by itself. Check your Claude account.", the request counts in the status-line
   number, and the next request gets a higher number than the one the spending record holds (FR-011).
8. **Given** no song is open and the person presses Create in the new-song window with the Claude API, **When** the studio is
   killed during that request and another song (or New Song) is opened after the restart, **Then** the notice lists the
   request with ", for a new song that wasn't stored", at every opening, it counts in the status-line number, and the scripted
   provider receives 0 requests (ruling 450).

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
4. **Given** an amount held and an amount settled in project B's journal and a cap that project A's request fits only without
   B's amounts, **When** A sends, **Then** it is refused with `journal.over_pot` before its open line and 0 requests are sent.
5. **Given** another studio window holds the cost limit lock, **When** a send waits past its lock wait, **Then** it is refused
   with `journal.lock_timeout`, 0 requests are sent and no open line is written.

### Edge Cases

- A torn or damaged line in `calls.jsonl` is skipped, never repaired; the notice counts only readable open lines and, when
  any line is damaged, adds MG-4776's sentence that names the lines ("Line N of this song's record of Claude API requests is
  damaged. Requests may be missing here. Check your Claude account before you send anything again.", MG-4776 FR-002), with
  no time (a damaged line has no readable time or model). The notice is shown for that sentence alone too. A line written by
  a newer version gets MG-4776's newer-version sentence instead.
- A request sent from the new-song window, with no song stored, is cut off by a stop: its song is gone, so its open line's
  `no_stored_song` mark makes every later opening of any song list it, tagged ", for a new song that wasn't stored", until it
  is settled (ruling 450).
- More than 20 open calls: the 20 newest are listed, newest first within each group (held, no known outcome, not in the
  spending record, entry can't be read, spending record can't be read, answered and booked, ended without a charge); every
  group with calls keeps its sentence, and a group with calls not listed ends "and N older ones".
- A held call (reserved or dispatched) may have stopped with the studio, may still be running in this or another window, or
  its end may not have been saved (a full disk); the held sentence says all three (ruling 377, RECHECK c 5) and calls none lost.
- A missing calls.jsonl beside the song's spending record is named and refused by MG-4776 (ruling 367), also when that
  spending record is damaged or can't be read (its own sentence, fifth revision).
- An older copy of calls.jsonl, or an open line lost after its reservation: the song's spending record still holds amounts for
  requests it doesn't list; the notice names how many (T065).
- An open line whose `journal` value is unknown: entry can't be read (RECHECK f 3).
- An open line whose reservation is in no journal, or whose journal entry names another request (ids repeat after a new
  cost record): not in the spending record, possibly charged, its cost may not count. Beside a damaged journal line: entry
  can't be read, an amount may still count. Its journal can't be read (a folder without access rights included): "The
  spending record (`<file>`) can't be read. No request is sent through the Claude API from the AI verbs until it can. Close
  other programs that use it, or put it back from a backup."
- The claude-api folder can't be read: the notice says that the record of earlier Claude API requests can't be read; nothing
  is sent.
- A song whose workspace id is empty ("studio-song" key): its open calls are shown when such a song opens; every such song
  shares that one project folder and journal.
- Mock calls (`mock: true` on the open line) are named "mock, never charged"; the charge sentence is said only of real calls.
- An open line whose reservation is already settled (a failed close, or a stop between settling and closing) is worded by
  its final state: charged → answered and booked; rate limited, spend refused or not sent → ended without a charge; uncertain
  (a cancel, an answer with no known cost, HTTP 500) → no known outcome, amount still counted. None of these is called held
  because of the settle line alone.
- An open call the person already sent again (a `resend` line names it and the new call's open line exists) keeps its group,
  amount and "still counts" sentence and is marked "sent again by you" with that time; a resend whose open line was never
  written marks nothing.
- A window that asks no questions (no recovery prompt, for example the smoke test) shows the count of calls with an unknown
  outcome in the status line, after the message already there, never a modal box; a normal `--workspace` start asks questions.
- A workspace whose id is empty uses the "studio-song" key, the same as the AI panel.
- Closed calls with an unknown outcome (cancelled, HTTP 500) are not listed here; MG-4666's indicator owns them.
- An older studio binary running at the same time books in the shared journal without the limit lock (accepted, named).
- The person never used the API route: no folder, no notice, no file created.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the studio opens a song (writable or read-only), it MUST read the open call records of that song's project
  under `claude-api/projects/<project key>/` and, if there is at least one, show one notice once the song has finished opening,
  before the AI panels take input. It is shown at every song-opening step: the shared after-open step of every workspace door
  (including New Song) and the `.mgproj` open; MIDI import opens no song and shows nothing. The project key is the one the AI
  panel sends with: the document's workspace service id, or "studio-song" only when that id is empty. Every opening also lists
  the open calls marked `no_stored_song` of every other project folder (requests of the new-song window, whose song had no
  stored folder; ruling 450), each tagged ", for a new song that wasn't stored". The name of a journal in the notice is made
  from the paths alone and never stops the opening (reader 4). The notice is a message
  box with one OK button; in a window that asks no questions it is a status line with the count of calls with an unknown
  outcome instead, added after the message already shown, never a modal box.
- **FR-002**: The notice MUST name, per open call, the open time (UTC, to the minute), the model, the key label and the
  reserved amount (the open line's worst case, in USD with 4 decimals; "reserved amount unknown" when the line has none, never
  0), and "mock, never charged" for mock calls. It MUST group the calls by the journal state of each line's reservation and
  word each group truthfully, under the title "Claude API requests whose record wasn't closed": (a) held (reserved or
  dispatched): "These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, they may still be running in this or another window, or their end couldn't be saved." (ruling 377, one sentence for every window), they may have been charged (said only when one of them is not a mock), the amount stays
  counted against the cost limit, the studio did not and will not send them again by itself; (b) no known outcome (settled uncertain): they ended with
  no known outcome and their record was not closed, may have been charged (as in a), the amount stays counted, not sent again
  by the studio; (c) answered and booked (charged): record not closed, no amount held; (d) ended without a charge (rate
  limited, spend refused, not sent): record not closed, no amount held; (e) not in the spending record (the reservation is in
  no journal, or its entry names another request): possibly charged, "The spending record has no entry of their own for them, so their cost may not count against your cost limit." (RECHECK c 2);
  (e2) entry can't be read (not found in a journal with a damaged line): possibly charged, "An amount may still count against
  your cost limit."; (f) spending record can't be read: possibly charged, "The spending record (`<file>`) can't be read. No
  request is sent through the Claude API from the AI verbs until it can. Close other programs that use it, or put it back
  from a backup." Group (c) adds "Their cost counts against your cost limit." when one of its calls is not a mock. The order
  is a, b, e, e2, f, c, d. Groups (a) and (b) show the reserved amount; (e), (e2) and (f) show ", highest possible cost X USD"
  when the open line has a worst case. A reservation belongs to a call only when its entry also names that call's request (an
  entry not named "api-call-N", a block's, by its id alone). An open line with an unknown `journal` value is in group (e2).
  Every group with calls MUST be named with its sentence; at most 20 calls are listed in all, the newest, newest first within
  each group, and a group with calls not listed ends "and N older ones". Requests the song's spending record holds as
  reserved, dispatched or uncertain that no open line lists MUST be named with their number (T065). A call the person sent again stays in its
  group and is marked "sent again by you" with the resend's time, only when the new call's open line exists. The group (a) first
  sentence is the lead's ruling 377 for the owner's list (it replaces the OD-2 sentence, which was untrue for a running
  request); the rest of group (a) is owner wording (OD-2); the others are lead wording for the owner to confirm.
- **FR-003**: Opening a song, showing the notice and dismissing it MUST send nothing, book nothing and write nothing to the
  call records or journals.
- **FR-004**: The notice MUST appear at every opening while the record stays open (for a call marked `no_stored_song`: at
  every opening of any song); only a closing line written by the person's explicit step through MG-4666 removes it. Nothing records a late answer after a stop.
- **FR-005**: Every product reader that counts, sums, compares or exports studio call records of more than one file, route or
  arm together MUST run the arm pooling check first and refuse with `gen.arms_mixed`, naming the arms, when they differ. A list
  that shows each record with its own route label is not pooling. The one such reader is Proof D (`studio proof-d`); `tools/`
  holds none. Its check is a guard: today it reads only the Claude Code records folder, so the mixed case arises only from a
  planted or hand-copied API line; telling two Claude Code arms apart is out of scope (those records carry no arm).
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
  when any journal in the sum, or the folder that lists the project journals, cannot be read (`route.api.limit_unreadable`; an
  unreadable journal never counts as zero) or when the lock cannot be taken in time (`journal.lock_timeout`). A journal that
  is known not to exist yet counts as zero; one whose existence check itself fails (a folder without access rights) is
  unreadable. An amount held or spent in another project's journal counts exactly as one in the shared
  journal. The lock is held from the sum until the reservation line is written and is released before the provider send, so a
  long send in one window never makes another window's send wait.
- **FR-009**: No change may resend, settle or close an open call by itself (MG-3655 FR-007, constitution III).
- **FR-011**: Requests the song's spending record holds as reserved, dispatched or uncertain under an "api-call-N" name that
  no open line of the song's calls.jsonl lists MUST be counted in the notice (the contract's unlisted sentence: the number of
  them, that they may have been sent, that their amounts still count and that the studio will not send them again), MUST count
  as calls with an unknown outcome, and their numbers MUST never be given to a new request (T065, RECHECK c 6). "The song's
  spending record" is the song's own project journal only: the shared journal (the one budget journal of every song before
  this feature) is not read for this count or for the numbers, because its entries name no song. Its held amounts still count
  in the cost limit (FR-008), and an open line that names it is shown as before (judge 6b, T078). An amount seen as unlisted
  is checked against the record read again, so that a request another window is sending at that moment isn't named (T076).
- **FR-010**: Tests MUST use the scripted mock provider only and make no outbound connection; the studio runs offscreen.

### Key Entities

- **Open call**: an `open` line with no `close` line: id, call number, project key, model, key label, open time, reserved
  amount, mock flag, the `no_stored_song` mark (sent for a song with no stored folder, ruling 450), its group from the
  journal state of its reservation (held, no known outcome, not in the spending record, entry can't be read, spending record
  can't be read, answered and booked, ended without a charge) and, when a `resend` line names it and
  the new call's open line exists, the resend's time.
- **Project journal**: the budget journal of one project's folder.
- **Shared journal**: the earlier `claude-api/budget-journal.jsonl`, kept unchanged. It counts in the limit; it is not read
  for FR-011, since its entries name no song.
- **Notice**: the reopen message listing the open calls of the song being opened.

## Success Criteria *(mandatory)*

- **SC-001**: With one planted open call, the reopened song shows 1 notice naming that call, the scripted mock provider counts
  0 requests, `calls.jsonl` and every journal are byte-identical before and after, and no file or folder is created. With one
  killed request of the new-song window, each of 2 openings of another song and 1 New Song opening shows it (3 of 3), with
  0 requests and no file changed.
- **SC-002**: With 0 open calls for the song, 0 notices are shown and 0 files are created.
- **SC-003**: 100% of the listed pooling readers refuse a planted mixed set with `gen.arms_mixed`.
- **SC-004**: After migration the shared journal is byte-identical (same bytes before and after) and no `.quarantine` file
  appears beside it; a request that only the held shared amount, or only another project's held and settled amounts, pushes
  over the limit is refused with 0 sends; the test of the other project's amounts fails when the sum covers only the shared
  journal and the project's own.

## Assumptions

- Until MG-4833 is in, a song whose spending record has vanished starts a new one at 0, and paid sends go on; the
  not-in-record sentence ("may not count") is true with and without MG-4833 (RECHECK c 2).
- MG-4716 joins main only together with MG-4776, which takes the call number and writes the open line under the limit lock and
  writes record lines that a cut-off line can't swallow (fourth revision).

- The person's way to settle or abandon an open call (Retry/Abandon), the status indicator "N requests with no known outcome,
  not resent" and the durable receipts of single sends belong to MG-4666; this feature shows the API route's open calls and
  feeds their count to that indicator when it exists. MG-4667 owns the lost-save and receipt-landing wiring at reopen; the
  notice is shown in the same opening step and must not hide its messages. MG-4710 owns per-role call budgets and is unaffected.
- Lost work: the answer of an open call is not in the call records, so this feature cannot recover
  it; the notice says only that the outcome is unknown. Getting the work back means a new request through MG-4666's door,
  which the person starts.
- The earlier-sends list of MG-4303 FR-030 does not list API route calls (`src/workspace/private_present.cpp:155-180`); this is
  reported to the lead as a finding for the MG-4303 follow-up, not fixed here.
