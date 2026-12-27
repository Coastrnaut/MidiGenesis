# Feature Specification: A damaged line in the record of paid requests is named, and nothing is sent twice because of it

**Feature Branch**: `feat/mg-4776-call-log-damage`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4776, from research sweep H, finding H3. The lead confirmed it in the code of main.

## Overview

For each song, the studio keeps a record of its paid Claude API requests. Each request writes a line before it is sent (the open line) and a line when its answer is there (the closing line). A request with an open line and no closing line has no known outcome: it may have been charged. MG-4716 shows such requests when the song is opened. A person may send such a request again, once, with the key saved in its open line; this writes a resend line. No button offers that today.

When the computer stops while a line is being written, or the disk damages one, the line can't be read. Today the studio skips it without a word:

1. If it was an open line, a request that may have been charged disappears.
2. If it was a resend line, the same request could be sent a second time with the same key.
3. If a line was cut off, the next line is written right behind it, and both are lost. In existing records one damaged line can therefore hide two requests.

## Clarifications

### Session 2026-12-25

The build agent took these defaults in an autonomous run. Each can be changed later.

- Q: Must a damaged line that stands before the request's open line also stop a resend? → A: No. A request's lines always come after its open line, so an earlier damaged line can't be about it.
- Q: Can the person mark a damaged line as checked, so that the notice stops? → A: Not in this feature. The notice comes at each opening, and the record is never changed. A way to settle it is listed for the lead.
- Q: Does a damaged line count against the cost limit? → A: No. The amount is held by the budget journal, which is a separate record with its own checks.
- Q: Is a line that a newer version of the studio wrote damaged? → A: No (the lead's rule). It is named with a sentence of its own and isn't counted as damaged. It may still be about a request, so a resend is refused as with a damaged line.
- Q: Does a record that can't be read at all stop a new send? → A: Yes (ruling 294). Nobody can tell what was sent before. One damaged line in a record that can be read doesn't.
- Q: Does a damaged line in one song's record stop sends of that song or of others? → A: No. Only a resend of the same song is refused. A new send goes on as before.

### Session 2026-12-26 (after the independent reader's judge-4716-4776.md)

Source: `C:/GIT/MidiGenesis-tmp/judge-4716-4776.md` (points 2, 3 and 5); the lead's ruling 451. New sentences are lead wording
for the owner's list.

- Q: Does an empty record let a song send while the record of its costs is damaged or can't be read? → A: No (ruling 451,
  FR-016 stays). An empty `calls.jsonl` beside a damaged or unreadable cost record is refused like a missing one
  (`route.api.record_missing`), with its own sentence (contract). An empty record beside a cost record that can be read
  still sends (US4 scenario 2).
- Q: When does a song's title leave `song.json`? → A: At once, when the person deletes the AI exchanges; for a deleted or
  moved record, at the next Claude API send of any other song (FR-015).
- Q: Is a resend also checked against the record of the song's costs? → A: Yes. A call that the cost record shows as
  answered, charged, rate-limited or not sent is refused with `route.api.resend_not_uncertain`; a cost record that can't be
  read refuses with `route.api.resend_record_damaged`; a call it doesn't hold goes on to the other checks (FR-004).

### Session 2026-12-26 (after the second independent reading judge-4716-4776-second.md)

Source: `C:/GIT/MidiGenesis-tmp/judge-4716-4776-second.md` (at 2c98f515d8; CHK003, CHK012 and the acceptance criteria of
FR-015). Autonomous defaults, reversible lead decisions; wording only, nothing the product does changes.

- Q: Does a missing record, or an empty one beside a damaged cost record, also stop a resend? → A: Yes, first, with the same
  code and message as a new send (FR-016, `route.api.record_missing`); FR-004 now says so, and US4 scenario 7 and an edge
  case show it.
- Q: How is FR-015 accepted? → A: By US4 scenario 8 and an edge case: the song's own next send writes the title again (corrected below), the
  title goes at the next Claude API send of another song, and at once when the AI exchanges are deleted.
- Q: Does the refusal of the song's own send name the song by its kept title? → A: No (addendum of the second reading, E3).
  FR-016's refusal names the file only; the kept title is read only for FR-014's message about another song's record that
  can't be read. The song's own send writes its title again. FR-015, US4 scenario 8 and the edge case say so.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person is told that a request may be missing (Priority: P1)

A person opens a song whose record has a damaged line.

**Why this priority**: the line may stand for money that was spent. Only the person can check their account.

**Independent Test**: put half a line at the end of a song's record, open the song and read the notice.

**Acceptance Scenarios**:

1. **Given** line 4 of a song's record is damaged, **When** the song is opened, **Then** the notice of MG-4716 names line 4, says that requests may be missing, and asks the person to check their Claude account before they send anything again.
2. **Given** two damaged lines, **When** the song is opened, **Then** the notice names both and says that requests may be missing.
3. **Given** a window that asks no questions, **When** the song is opened, **Then** the status line says the same, also beside the number of requests with no known outcome.
4. **Given** a record without damage, **When** the song is opened, **Then** the notice is the same as with MG-4716 alone.

---

### User Story 2 - A damaged line never lets a request go twice (Priority: P1)

A request has no known outcome, and a line after its open line is damaged. A later door asks to send the request again.

**Why this priority**: a second send costs money again. This must hold before any button offers it.

**Independent Test**: cut a resend line at every character and try the resend each time.

**Acceptance Scenarios**:

1. **Given** a damaged line after the request's open line, **When** a resend is asked for, **Then** it is refused, the message names the line, and nothing is sent or reserved.
2. **Given** the request's own open line is damaged, **When** a resend is asked for, **Then** it is refused in the same way.
3. **Given** the only damaged line stands before the request's open line, **When** a resend is asked for, **Then** it goes, since that line can't be about this request.
4. **Given** two windows use the same key at nearly the same time, **When** the second one writes its resend line, **Then** it is refused, nothing is sent, and its reserved amount is let go.
5. **Given** a request that was answered and charged but whose closing line couldn't be written, **When** a resend of it is asked for, **Then** it is refused with `route.api.resend_not_uncertain`, because the record of the song's costs shows that it ended, and nothing is sent.

---

### User Story 3 - Later records stay readable (Priority: P1)

A line was cut off. The person goes on and sends the next request.

**Why this priority**: otherwise one fault damages the next record too.

**Independent Test**: put half a line at the end of the record, send, and read the record.

**Acceptance Scenarios**:

1. **Given** a cut-off last line, **When** the next request is sent, **Then** its open and closing lines can be read, and the cut-off line is unchanged.
2. **Given** a damaged line that still shows its request number, **When** the next request is sent, **Then** it gets a higher number.

---

### User Story 4 - A record that is gone or can't be read stops the sends (Priority: P1)

The person opens a song whose record of requests was deleted, or can't be read. The studio doesn't act as if nothing had been sent.

**Why this priority**: a request that may have been charged would disappear without a word, and new paid requests would go on.

**Independent Test**: send once, delete the record, and send again.

**Acceptance Scenarios**:

1. **Given** the song's record is missing and its budget journal holds a charge or a reserved amount, **When** the person sends, **Then** nothing is sent or reserved, and the message names the file and what the person can do. The notice at opening says the same.
2. **Given** that state, **When** the person puts the record back or makes an empty file with its name, **Then** a send goes again.
3. **Given** the record of any song can't be read, **When** the person sends, **Then** nothing is sent or reserved, and the message names the song and the file.
4. **Given** a song's first send stops between the reservation and the open line, **When** the song is opened again, **Then** its record exists, so it isn't called missing.
5. **Given** the song's record is missing and its budget journal is damaged or can't be read, **When** the song is opened or the person sends, **Then** nothing is sent or reserved, and the notice and the message say that the record of its costs is damaged or can't be read, name both files, and say that the studio can send again only once the journal can be read.
6. **Given** the song's record is there but empty and its budget journal is damaged or can't be read, **When** the person sends, **Then** nothing is sent or reserved, and the message says that the record is empty and the cost record must be put back (ruling 451).
7. **Given** the song's record is missing and its budget journal holds a reserved amount, **When** the person sends one of its calls again, **Then** the resend is refused with the same code and message as a new send (FR-016), and nothing is sent or reserved.
8. **Given** the song's call record was deleted or moved away, **When** the song itself sends, **Then** the send is refused with FR-016's message, which names the file, and the send writes the song's title beside its record again; **When** another song next sends through the Claude API, **Then** the title is no longer kept. **Given** the person deletes the records of the song's AI exchanges, **Then** the title goes at once (FR-015).

### Edge Cases

- The last line is whole and only its line end is missing: it counts as a normal line.
- A line can be read but isn't a record of this kind: it is treated as damaged, since nobody can tell what it was.
- A record has an event word or a schema number that only a newer version of the studio knows: it isn't damaged. The notice names the line and says that a newer version wrote it.
- A record says that an answer was kept (MG-4803): it is a normal record. The request was answered, so it isn't sent again.
- A closing line is damaged: the request is shown as having no known outcome, and the damaged line is named too. "May be missing" is then too careful, but never wrong in the costly direction.
- One damaged line hides several requests: the message gives no number of requests, because the studio can't know it.
- The damaged line doesn't show its request number: a later request can get the same number. The two are never mixed up in the record, because the damaged line is never read as a request.
- More than five damaged lines: the first five are named, then the number of the others.
- The record can't be read at all: MG-4716's sentence about that stays, and nothing is sent, neither again nor new, until it can be read (ruling 294). This holds for the record of any song, as with the budget journals, since the request numbers are shared.
- The damaged line stays in the record, so the notice comes at each opening of the song.
- The call record lost a closing line, but the record of costs shows the request ended: a resend is refused, so an answered request is never sent twice; when the cost record can't be read, the resend is refused as well.
- An empty call record beside a damaged cost record: no send until the cost record can be read (ruling 451).
- A missing call record, or an empty one beside a damaged cost record, also stops a resend, with the same message as a new send (FR-004, FR-016).
- The song's call record is deleted or moved away: the song's own next send writes the title again (its refusal names the file, not the song); the title goes at the next Claude API send of any other song, and at once when the person deletes the song's AI exchanges (FR-015).
- A damaged line never stops a new send, and never counts against the cost limit; the budget journal holds the amount.
- Two windows send at nearly the same time: they never get the same request number.
- The record is in use elsewhere for more than 10 seconds: the send is refused and its reserved amount is let go, as for any record that can't be written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A line of the record that can't be read as a record MUST be counted, with its line number, wherever the studio shows a song's open requests, chooses a new request number or checks a resend. It MUST NOT be changed or removed.
- **FR-002**: The notice of MG-4716 MUST name the damaged lines, say that requests may be missing without giving a number, and ask the person to check their Claude account before they send anything again. No second notice may be added.
- **FR-003**: The status line of a window that asks no questions MUST say the same, also beside a number of open requests.
- **FR-004**: A resend MUST be refused with its own code when a damaged line stands after the open line of that request, when no open line of that request is found and any line is damaged, or when the record can't be read. It MUST also read the record of the song's costs: a resend MUST be refused (route.api.resend_not_uncertain) when the cost entry of that request shows that it ended (charged, rate limited, spend refused or not sent), and (route.api.resend_record_damaged) when that cost record can't be read, so that an older copy of the call record or a failed closing line never lets an answered request be sent again. A resend of a song whose record is missing, or empty beside a cost record that is damaged or can't be read, MUST be refused first, with the code and message of FR-016 (route.api.record_missing), before the checks above.
- **FR-005**: The resend checks MUST be made again in the same locked step that writes the resend line. A refusal there MUST send nothing and MUST let the reserved amount go.
- **FR-006**: Each new line MUST start on a line of its own.
- **FR-007**: The bytes of a normal line MUST stay as they are, and older records MUST read as before.
- **FR-008**: A new request MUST get a number higher than every number that the readable and the damaged lines show, in every record (one that can't be read at all: FR-014). Two windows MUST NOT get the same number at the same time.
- **FR-009**: The lock of the studio-wide cost limit MUST NOT be held while a request is at the provider.
- **FR-010**: This feature MUST NOT add a button or any other door that resends.
- **FR-011**: The messages MUST NOT show a key or any text of a request. Only the messages of FR-014 and FR-016 show a folder: that of the file.
- **FR-012**: A damaged line MUST NOT stop a new send.
- **FR-013**: A line that a newer version of the studio wrote MUST be named in the same notice and status line with a sentence of its own, and MUST NOT be counted as damaged. It MUST stop a resend in the cases of FR-004, with a code of its own, and MUST NOT stop a new send. Its request number counts for FR-008.

- **FR-014**: When the record of any song can't be read at all, a new send MUST be refused with a code of its own. The message MUST name the song and the file, and MUST say what the person can do: close other programs that use the file, put it back from a backup, or look in the Claude account, move the file away and put an empty file in its place. After each of these a send MUST go again; after the last one, a new request can get a number that the moved record already used, unless the song's own cost record names it. When the name of another song isn't known (its last send was made in an earlier version), the message MUST say so and still name the file. Nothing MUST be reserved or sent.
- **FR-016**: When a song's record is missing although its own budget journal holds a reserved amount, an amount with no known outcome or a charge, has a damaged line, or can't be read, a new send of this song MUST be refused with a code of its own, and nothing MUST be reserved or sent (ruling 367). The message, the notice at opening and the status line MUST name the file and say what the person can do: put it back from a backup, or look in the Claude account and make an empty file with its name. After the empty file, a new request MUST get a number above every number that the record of its costs still names. When the budget journal is damaged or can't be read, the message says so, and an empty file alone doesn't let the song send: the journal must be put back too (MG-4716 fifth revision). Other songs MUST go on. The studio MUST make an empty record before a song's first reservation.
- **FR-015**: The song's title is kept only for FR-014's message, which names another song whose record can't be read. It MUST go when the person deletes the records of the song's AI exchanges (at once, by that deletion), or deletes or moves its call record away (at the next Claude API send of any other song; the song's own next send writes it again, also when FR-016 refuses that send, whose message names the file only). It MUST NOT be in a song archive or a backup. A title that looks like an access key MUST NOT be written.

### Key Entities

- **Record of requests**: one line per event of a song's Claude API requests: open, closing or resend.
- **Damaged line**: a line that isn't a readable record of this kind.
- **Line of a newer version**: a readable record of this kind with an event word or a schema number that this version doesn't know.
- **Resend key**: the word saved with an open line that allows one resend of that request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every possible cut of a resend line, 0 requests are sent again and 0 is reserved for them.
- **SC-002**: In every tested case of damage, the notice names the right lines and no number of requests.
- **SC-003**: After a cut-off line, 100% of the later lines can be read.
- **SC-004**: Opening a song with a damaged record writes 0 bytes.
- **SC-005**: The notice, the status line and the refusals hold 0 keys and 0 words of a request, and 0 folders except in the messages of FR-014 and FR-016.
- **SC-008**: With a missing or unreadable record, 0 requests are sent and 0 is reserved for the song; after the person's step a send goes in 100% of the tested cases.
- **SC-006**: While a request is at the provider, another window can take the lock of the cost limit in 100% of the tested cases.
- **SC-007**: The studio has 0 buttons, menus and commands that resend.

## Assumptions

- MG-4716 is there; its notice, status line, groups and limit are used as they are. Its sentence "Some lines could not be read." is replaced by the one that names the lines.
- MG-4774's shared step is there.
- The record of the money itself (the budget journal) is another file with its own checks; it isn't changed here.
- No product code calls the resend today. This was checked by a search on 2026-12-25.
- An older version of the studio that is open at the same time doesn't know the lock of this record.
- Tests use a scripted provider; nothing is sent to a real one.
