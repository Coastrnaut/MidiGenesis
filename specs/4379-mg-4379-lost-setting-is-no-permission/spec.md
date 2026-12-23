# Feature Specification: A lost or damaged protective setting is never read as permission

**Feature Branch**: `feat/mg-4379-lost-setting-is-no-permission`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4379 (widened by the lead on 2026-12-23; rows 1, 2, 3 and 5 of the sweep over damaged settings). Some settings
protect the person: the network mode, the request, token and cost limits, and "Show the payload before sending". When such a
setting is lost or holds nonsense, the program reads it as "not set", and "not set" means "allowed": Claude Code and the Claude
key check go online although Offline was chosen, a limit becomes "no limit", and the payload is not shown. In addition every
normal close of the studio writes over a damaged settings file, so what was lost is lost for good and nobody is told.

## Clarifications

### Session 2026-12-23 (documented defaults; nobody was asked)

- Q: After a damaged file was written anew, do settings that could still be read count again at once? → A: No. Nobody can know what else is
  missing, so the mode, the limits, the payload choice and the retention are confirmed once; the values that can be read are shown (FR-010).
- Q: Does a lost limit also stop a model on this computer and Claude Code? → A: No. The limits guard money. A model on this computer is free,
  and Claude Code runs on a subscription with its own guard (FR-004).
- Q: How are settings without the new mark read? → A: As complete when the lines of their version are there. A missing mode without the mark
  is "never chosen", as today; the mark is added at the next normal close (FR-013).
- Q: What happens when no copy can be made? → A: Nothing is written over the file; the studio goes on with the strict settings, says that
  changes are not kept, and tries again at the next start (FR-009).
- Q: Is the person told before the write also when the damage comes while the studio runs? → A: The copy is always made first. The message
  comes before the write at the start, and directly after it in an open window, because a background read must not wait for a click (FR-008).

### Session 2026-12-23, after the first independent reading (documented defaults; nobody was asked)

- Q: How is a settings file recognised that was cut off, so that what is missing never counts as "never set"? → A: In two ways. A file whose
  last line has no end, or that holds a zero byte, is damaged. For a cut that leaves only whole lines, a small record kept apart from the
  settings names what was ever stored; what the record names and the settings lack is lost (FR-014, FR-015).
- Q: Does the record also count when the whole settings file is gone, for example because the person deleted it? → A: Yes. The program cannot
  know who removed it, and choosing again costs one minute. Only without the record is it a new installation (FR-015).
- Q: When is a person told of damage that was met while the studio was closing? → A: At the next start, before the window opens, with the
  copy's name; it is remembered until it was shown (FR-008).
- Q: What holds when neither a copy nor a temporary file can be made? → A: Everything this feature protects counts as lost until the program
  ends, nothing the person changes in the settings is kept, not even for this run, and the message says so (FR-009).
- Q: What happens to song backups while their settings cannot be read? → A: New ones are still made and none is deleted. How the person
  confirms the backup settings is MG-4380 (FR-016).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My Offline holds, also when the program can no longer read it (Priority: P1)

The person chose a network mode. Later its line is missing from the settings, or the settings file is damaged. Claude Code and the
key check send nothing. The message says that the stored network mode cannot be read and where to choose it again.

**Why this priority**: something leaves the computer against the person's choice.

**Independent Test**: choose Offline, take the stored mode away, ask for a Claude Code send and run the check of a Claude key; count
the program starts and the requests.

**Acceptance Scenarios**:

1. **Given** a mode was chosen and its line is lost, **When** Claude Code is asked to send, **Then** the program is not started,
   nothing is sent, and the message names the network mode and "Models > Network mode".
2. **Given** the same, **When** a Claude key is checked, **Then** nothing is sent.
3. **Given** the same, **When** the person opens the Models panel, **Then** it says that the chosen mode cannot be read and that
   everything stays offline, and picking an entry, also the one shown, puts it right.
4. **Given** a lost mode, **When** the person only adds or removes a host, **Then** the mode still counts as lost.
5. **Given** a mode was never chosen, **When** Claude Code is asked to send, **Then** it works as it does today, with today's note.
6. **Given** a mode was chosen and the settings file is later cut off at any place, also exactly between two lines, filled with zero bytes from
   there on, or without its whole network section, **When** Claude Code is asked to send or a Claude key is checked, **Then** nothing is sent
   unless the stored mode is still there unchanged and allows it.

---

### User Story 2 - A lost limit is not "no limit" (Priority: P1)

The person set limits in the Provider studio. One of them is lost or holds nonsense. No paid request is sent until the person has
looked at the values and pressed "Use these limits", or has set the lost limit again.

**Why this priority**: it costs the person money they did not agree to spend.

**Independent Test**: enter three limits, take one away or replace it by nonsense, then use Compose with Claude and "Check status"; count
the requests that reach the model.

**Acceptance Scenarios**:

1. **Given** one of the three limits is lost, **When** a paid request is asked for, **Then** 0 requests are sent and the message names
   that limit, the Provider studio, "Cost and budget" and the button.
2. **Given** a limit holds text, a negative number, a number out of range or a list, **Then** the same.
3. **Given** the version of the settings makes no sense or is newer than the program, **Then** all three limits count as lost.
4. **Given** lost limits, **When** the person presses "Use these limits", **Then** the values shown count (0 = no limit) and paid
   requests go on. **When** the person changes one lost limit instead, **Then** only that limit is known again.
5. **Given** lost limits, **When** a model on this computer is used, **Then** it goes on: it costs nothing.
6. **Given** a stored 0, **Then** it is the person's "no limit", as today.
7. **Given** limits were stored and the settings file is later cut off or filled with zero bytes as in story 1, or its whole Provider studio
   section is gone, **Then** every limit is either still the stored one or counts as lost.

---

### User Story 3 - A lost "show the payload" shows it (Priority: P2)

**Why this priority**: the person asked to see what goes out; without it they approve unseen text, but consent and limits still hold.

**Independent Test**: switch it on, take its line away, press "Check status" and see whether the payload is shown.

**Acceptance Scenarios**:

1. **Given** the choice is lost or is neither yes nor no, **When** a request that the choice covers is asked for, **Then** the payload is
   shown first, and a no sends nothing.
2. **Given** the same, **Then** the Provider studio says why it is switched on, and the person's own choice puts it right.

---

### User Story 4 - A damaged settings file is kept, and I am told, before anything writes over it (Priority: P1)

**Why this priority**: without the copy the loss is final, and the person never learns of it.

**Independent Test**: put a damaged settings file in place, start and close the studio, compare the bytes of the copy.

**Acceptance Scenarios**:

1. **Given** a damaged settings file, **When** the studio starts, **Then** a copy with the same bytes lies beside it, and the person is
   told while the damaged file is still untouched. Then the file is written anew with what can still be read.
2. **Given** an earlier copy, **When** the file is damaged again, **Then** a new copy is made and the earlier one is unchanged.
3. **Given** no copy can be made, **Then** the damaged file is not written, the person is told that changes are not kept, and the strict
   reading of stories 1 to 3 holds.
4. **Given** the file was written anew, **Then** the mode, the three limits, the payload choice and the transcript retention count as
   lost until the person sets or confirms them, and no transcript is deleted by the old retention. The retention is confirmed by entering a
   number of days in the Provider studio, also the number that is shown.
5. **Given** the file is damaged while the studio is open, **When** the studio next writes its settings, **Then** the copy is made first and the
   open window shows a warning with the copy's name.
6. **Given** the damage is met while the studio closes, **When** the studio is started again, **Then** the person is told once, with the copy's
   name, and not again at the start after that.
7. **Given** neither a copy nor a temporary file can be made, **Then** the damaged file keeps its bytes, no paid request and no Claude Code
   request is sent, and the message says that changes are not kept.
8. **Given** a damaged file, **Then** no song backup is deleted while the backup settings count as lost.

---

### User Story 5 - Nothing changes for everybody else (Priority: P1)

**Why this priority**: an update must not make every person confirm settings that are whole.

**Independent Test**: start with no settings, with hosts but no mode, and with complete settings of an earlier version.

**Acceptance Scenarios**:

1. **Given** a new installation, **Then** no question, no message and no new limit appears.
2. **Given** hosts were entered but a mode was never chosen, **Then** the behaviour is today's.
3. **Given** settings of an earlier version with all lines of their version, **Then** they count as complete without a new mark.

### Edge Cases

- The whole settings file, or on Windows the whole group in the registry, is missing, or the file is empty: with the record of FR-015 the
  settings count as lost. Without it (never used, or only used by an earlier version) this cannot be told from a new installation.
- The record is missing too, for example because the whole folder was removed: a new installation. The record is there but cannot be read:
  everything it can name counts as stored once.
- The network mode of an earlier version was stored without the mark and is lost before the first normal close with this version: it cannot
  be told from "never chosen" and is read as that. A damaged text file is recognised also then.
- A file that ends exactly between two lines is not seen as damaged; what is missing is judged by the record, the marks and the lines that are
  there. A file cut behind "=" has a last line without an end and is damaged; with a line end behind the "=" the value is empty, which is no
  mode and no number, so it is lost.
- A file that a person wrote by hand and that lacks only the end of its last line counts as damaged: nobody can see that nothing is missing.
- An earlier version of the studio is used again after the damage: it does not know the marks and writes a lost limit as 0. This version then reads that 0 as "no limit". It cannot tell this 0 from the person's own; the copy of the damaged file still shows it.
- The settings are damaged while the studio runs: the copy is made before the first write, and the notice appears directly after it. When the
  first write is the one of the closing studio, the notice appears at the next start.
- Something that is not a file lies in the place of the settings: no copy is possible, story 4 scenario 3 holds.
- The file is damaged in a place that has nothing to do with these settings: nobody can know what else is missing, so all of them count as lost.
- Settings older than "Show the payload" (before 2026-11-30) lack its line; without a later line beside it that is not a loss.
- The automatic start test tells nothing and leaves a damaged file alone; it reads strictly and adds neither a mark nor the record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The program MUST tell a network mode that was never chosen from one that was chosen and cannot be read. The second MUST
  count as Offline for every sender, Claude Code and the Claude key check included.
- **FR-002**: Storing a chosen mode MUST store a separate mark that a mode was chosen. A missing mode beside the mark MUST count as lost.
  Editing hosts or local servers MUST NOT count as choosing a mode.
- **FR-003**: A request, token or cost limit that is missing beside other stored Provider studio settings, or that is not a number in its
  range, MUST count as lost and never as "no limit". A version that makes no sense or is newer MUST make all three count as lost.
- **FR-004**: While a limit counts as lost, no request that can cost money MUST be sent, on any way that follows these limits (Compose, the
  plan on the Create page, the region actions, the Composer session, the AI verbs with the Claude API, "Check status" and the batch). Free
  requests to this computer, "Test connection" of the Models panel among them (it accepts only addresses on this computer), and Claude Code (its subscription has its own guard), MUST go on.
- **FR-005**: The person MUST be able to confirm the limits shown with one button, or set a single lost limit. Saving another setting MUST NOT
  confirm a limit and MUST NOT write a lost limit as if it were known.
- **FR-006**: "Show the payload before sending" MUST be on when its value is neither yes nor no, or when its line is missing beside a line
  that was added later.
- **FR-007**: Every refusal and note MUST name the setting in plain words and the place where it is put right, and a refusal MUST say that nothing
  was sent. A refused request MUST NOT be repeated by itself, and no other provider MUST be asked in its place.
- **FR-008**: Before the program writes over a damaged settings file it MUST make a copy beside it with the same bytes, never over an existing
  file. At the start of the studio the person MUST be told before the write; for damage met later, in the open window directly after it, as a
  warning; and for damage met when no window can show it any more, at the next start. A notice that was not shown MUST be kept until it was.
- **FR-009**: Without a complete copy the program MUST NOT write the damaged file. It MUST say that changes are not kept. When it cannot use a
  temporary file either, everything of FR-010 MUST count as lost until the program ends.
- **FR-010**: After a damaged file was written anew, the network mode, the three limits, the payload choice and the transcript retention MUST
  count as lost until the person sets or confirms them: the mode by choosing one, the limits by the button or a new number, the payload choice by
  setting it, the retention by entering a number of days, also the one shown.
- **FR-011**: FR-001 to FR-006 MUST hold for settings in a text file and in the Windows registry.
- **FR-012**: The command line MUST judge the studio's stored mode by the same rule, MUST NOT write or copy the studio's settings, and commands
  that do not read them (the song factory and the music lanes) MUST NOT be stopped by them.
- **FR-013**: New installations, host lists without a mode, and complete settings of an earlier version MUST behave as today. The mark of
  FR-002 and the record of FR-015 are added to stored settings at the next normal close, never by the automatic start test.
- **FR-014**: A settings text file whose last line has no end, or that holds a zero byte, MUST count as damaged, besides one with a line that
  cannot be read.
- **FR-015**: A record apart from the settings (a small file beside a settings file, or a value outside the groups in the registry) MUST name
  which of the network mode, the limits, the payload choice and the backup settings were ever stored. What it names and the settings lack MUST
  count as lost. It MUST hold these names only. Taking back a connection that had stored the first mode MUST take the mode out of the record.
- **FR-016**: While the backup settings count as lost (after damage, or named in the record and missing), no song backup MUST be deleted, and the
  backup status MUST say so.

### Key Entities

- **Mark "a mode was chosen"**: stands beside the network mode; tells "lost" from "never chosen".
- **Mark "mode lost"** and **list of settings to confirm**: written after damage; each entry goes when the person sets or confirms it.
- **Copy of the damaged file**: `NAME.damaged-1`, `-2`, … beside the settings file. It holds everything the settings held, so it is as private as
  they are; the program never sends it and never removes it.
- **Record of what was stored**: `NAME.stored` beside the settings file, or a value of its own in the registry; names only, no values.
- **Damage not yet shown**: the copy's name, kept in the settings until the person was told.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a chosen mode lost, 0 program starts and 0 requests in every tested way, in both stores.
- **SC-002**: With each of the three limits lost or nonsense, 0 paid requests in every tested way, in both stores; 1 of 1 free local
  requests still goes out.
- **SC-003**: In every tested case of a damaged file the copy equals the original byte for byte, and no earlier copy changes.
- **SC-004**: A new installation and complete old settings give 0 new messages, 0 new questions and the same sends as before.
- **SC-005**: Every row of the repair has a test that fails on the code before it; a row that does not is taken out and named to the lead.
- **SC-006**: A complete settings file cut off at each of its bytes, and filled with zero bytes from each of its bytes on, gives for every
  cut the stored mode and the stored limits or "lost", and 0 times "never chosen" or "no limit".
- **SC-007**: Damage met at the close gives exactly 1 message over the next two starts.

## Assumptions

- Scope: rows 1, 2, 3 and 5 of the sweep. The request limit and derived limits of the Models panel, the lost account line, song backups
  (how they are confirmed, and values that make no sense; this feature only sets the mark and deletes nothing while it is there), the question about local models and the workspace id belong to MG-4380.
- Already right today and therefore not part of the repair, only kept by a test: a stored mode that is no known word counts as Offline;
  the command line refuses a text file with a line that cannot be read, because each run reads it for the first time.
- The list of recently opened songs is a separate file and protects nothing; it is not covered.
- Tests use a settings file of their own, or a registry key of their own that is removed again; never the person's settings.
- No privacy rule changes: nothing is sent, resent or switched to another provider by this feature. The copy and the record stay beside the
  person's settings on this computer and are never part of a song, an archive or a request.
- Public pages that name this behaviour and change with it: docs/guides/privacy-security.md, docs/guides/ai-composer.md, docs/cli/README.md.
- The settings files that exist today end with a line end, because the program itself writes them so.
