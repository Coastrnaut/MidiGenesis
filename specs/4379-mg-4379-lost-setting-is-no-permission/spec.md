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
   lost until the person sets or confirms them, and no transcript is deleted by the old retention.

---

### User Story 5 - Nothing changes for everybody else (Priority: P1)

**Why this priority**: an update must not make every person confirm settings that are whole.

**Independent Test**: start with no settings, with hosts but no mode, and with complete settings of an earlier version.

**Acceptance Scenarios**:

1. **Given** a new installation, **Then** no question, no message and no new limit appears.
2. **Given** hosts were entered but a mode was never chosen, **Then** the behaviour is today's.
3. **Given** settings of an earlier version with all lines of their version, **Then** they count as complete without a new mark.

### Edge Cases

- The whole settings file, or on Windows the whole group in the registry, is missing: this cannot be told from a new installation and is
  read as one. An existing empty file is read the same way.
- The network mode of an earlier version was stored without the mark and is lost before the first normal close with this version: it cannot
  be told from "never chosen" and is read as that. A damaged text file is recognised also then.
- A file that ends exactly between two lines is not seen as damaged; what is missing is judged by the marks and by the lines that are there.
- The settings are damaged while the studio runs: the copy is made before the first write, and the notice appears directly after it.
- Something that is not a file lies in the place of the settings: no copy is possible, story 4 scenario 3 holds.
- The file is damaged in a place that has nothing to do with these settings: nobody can know what else is missing, so all of them count as lost.
- Settings older than "Show the payload" (before 2026-11-30) lack its line; without a later line beside it that is not a loss.
- The automatic start test shows and writes nothing: it reads strictly and leaves the damaged file alone.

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
- **FR-007**: Every refusal and note MUST name the setting in plain words and the place where it is put right, and say that nothing was sent.
- **FR-008**: Before the program writes over a damaged settings file it MUST make a copy beside it with the same bytes, never over an existing
  file. At the start of the studio the person MUST be told before the write; for damage met later, in the open window directly after it.
- **FR-009**: Without a complete copy the program MUST NOT write the damaged file. It MUST say that changes are not kept.
- **FR-010**: After a damaged file was written anew, the network mode, the three limits, the payload choice and the transcript retention MUST
  count as lost until the person sets or confirms them.
- **FR-011**: FR-001 to FR-006 MUST hold for settings in a text file and in the Windows registry.
- **FR-012**: The command line MUST judge the studio's stored mode by the same rule, MUST NOT write or copy the studio's settings, and commands
  that do not read them (the song factory and the music lanes) MUST NOT be stopped by them.
- **FR-013**: New installations, host lists without a mode, and complete settings of an earlier version MUST behave as today. The mark of
  FR-002 is added to a stored mode at the next normal close, never by the automatic start test.

### Key Entities

- **Mark "a mode was chosen"**: stands beside the network mode; tells "lost" from "never chosen".
- **Mark "mode lost"** and **list of settings to confirm**: written after damage; each entry goes when the person sets or confirms it.
- **Copy of the damaged file**: `NAME.damaged-1`, `-2`, … beside the settings file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a chosen mode lost, 0 program starts and 0 requests in every tested way, in both stores.
- **SC-002**: With each of the three limits lost or nonsense, 0 paid requests in every tested way, in both stores; 1 of 1 free local
  requests still goes out.
- **SC-003**: In every tested case of a damaged file the copy equals the original byte for byte, and no earlier copy changes.
- **SC-004**: A new installation and complete old settings give 0 new messages, 0 new questions and the same sends as before.
- **SC-005**: Every row of the repair has a test that fails on the code before it; a row that does not is taken out and named to the lead.

## Assumptions

- Scope: rows 1, 2, 3 and 5 of the sweep. The request limit and derived limits of the Models panel, the lost account line, song backups
  (nothing is deleted while that setting cannot be read), the question about local models and the workspace id belong to MG-4380.
- Already right today and therefore not part of the repair, only kept by a test: a stored mode that is no known word counts as Offline;
  the command line refuses a text file that is damaged, because each run reads it for the first time.
- The list of recently opened songs is a separate file and protects nothing; it is not covered.
- Tests use a settings file of their own, or a registry key of their own that is removed again; never the person's settings.
- No privacy rule changes: nothing is sent, resent or switched to another provider by this feature. The copy stays in the person's own folder.
