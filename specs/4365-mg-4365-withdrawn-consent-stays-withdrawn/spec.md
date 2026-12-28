# Feature Specification: A withdrawn consent never comes back by itself (MG-4365)

**Feature Branch**: `spec/next-consent`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4365 (privacy). A program that slept through a withdrawal can write its older state over it, and the old consent stands again. A program
that wakes up can also delete the lock file of the next writer. Acceptance as in the ledger, AC-1 to AC-3.

**Covers MG-4642 as well**: "A stale consent lock can't let two waiters both hold it". Its acceptance: AC-1, two programs that wait at the lock of a
program that died can't both hold the store, so no withdrawal is lost; AC-2, a write that did not happen is reported and not told as success. Here:
story 3, scenarios 3 and 4, FR-006, FR-008, SC-005 and the planted faults 4642-*.

**The gap today** (read in this version, not reproduced; the first task reproduces it; the places are in research.md, section 1):

1. **Consents for AI providers.** A program changes the stored consents in three steps: it takes a lock, reads the file, puts a new file in its place.
   A lock older than 60 seconds is taken over. When the computer or the program sleeps for longer between the second and third step, another program
   can withdraw meanwhile. The sleeper wakes up, does not check the lock, and puts its old state back, the withdrawn consent included.
2. **The lock itself.** The sleeper then removes the lock file by its name, without checking whose it is. It can be the lock of the next writer, and a
   third program gets in beside it.
3. **Claude Code.** Each window reads the Claude Code consents once, at its start, and writes all of them back with every send and every changed
   setting, without any lock. With two windows no sleep is needed: withdraw in the first, send in the second, and the consent stands again in the
   file. The second window itself never notices the withdrawal and goes on sending.
4. The songs' consents for the AI verbs with the Claude API and the approvals of song batches have no withdrawal at all.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: How is a withdrawal kept so that no old state can undo it? → A: As a record of its own that is only ever added to. No program rewrites or removes
  it. A consent counts only when no later withdrawal covers it (FR-001, FR-002).
- Q: How is "later" decided? → A: By the order of the withdrawals, not by clocks. Each consent notes how many withdrawals there were when it was
  given. Clocks of a computer can be set back (FR-003).
- Q: What when the order can't be known: a damaged record, one missing in the row, a folder that can't be read? → A: Then the consents in doubt do not
  count, and the program asks again (FR-005).
- Q: Does a withdrawal in one window reach another open window? → A: Yes, before the next send of that window. A request that is already on its way
  there is not stopped (FR-004, Assumptions).
- Q: Do consents given before this version stay? → A: Yes, until the first withdrawal that covers them (FR-007).
- Q: What when the withdrawal itself can't be stored? → A: It counts in the program where the person made it, until a new yes there (more on 2026-12-25). How the person is
  told is MG-4353 (FR-006).
- Q: Entries are gone, and consents show it. How does the person get out of the doubt? → A: By the next yes. The program closes the gap with an entry
  of its own that covers everything before, and the new consent comes after it (FR-005).
- Q: What does a consent imported from very old settings count as? → A: As given before every withdrawal (FR-007).
- Q: Does the command line get a command to withdraw? → A: Yes (the lead, 2026-12-23). It only makes things stricter, so it asks no question. It names
  what it withdrew and what it could not store (FR-015, FR-016).

### Session 2026-12-25

After an outside reading of the written code.

- Q: A yes waits for its turn to be written, and the person withdraws meanwhile. Which one holds? → A: The withdrawal. The number that a consent
  notes is that of the moment of the yes (FR-003).
- Q: The withdrawal can't be kept. Does the consent stay in its file? → A: No. The program still removes it there, as it did before this feature, so
  that the next start doesn't bring it back (FR-006).
- Q: Two programs wait at the lock of a program that died. What then? → A: One takes it over. The other writes after it, or says that the store is
  busy (MG-4642, FR-008).

### Session 2026-12-26

After the judge's reading; reversible defaults by the agent.

- Q: Something that is no folder has the name of the record. What counts? → A: Like no folder: no withdrawal is known, because none was ever kept
  there, and a new one can't be stored, which is said. A person who replaces the folder by a file has the same limit as one who deletes it (Edge
  Cases).
- Q: Entries are gone, and a withdrawal came after the yes that is being stored. Does closing the gap make the consent count? → A: No. The withdrawal
  is the later word, and the program asks again (FR-005).
- Q: When does the passage in the privacy guide join? → A: After the owner's yes, together with the messages of MG-4353 (FR-013).

### Session 2026-12-27

At the join with MG-5234, by the lead.

- Q: Does a withdrawal hold for a request that waits at that moment, after "too many requests", for its turn within the requests a minute, or for the
  last look before Claude Code starts? → A: Yes, whoever withdraws. When the wait is over, nothing leaves (FR-004).
- Q: Does a studio with a profile of its own (MG-5234) share the withdrawals of the person? → A: No. The record lies beside the consent file, so it is
  in the profile. "Revoke all" there takes nothing from the person, and the other way round (FR-001).

### Session 2026-12-28

By the lead, after the first build.

- Q: A program is killed while it holds the lock. Is the store busy for good? → A: No. A withdrawal is stored without the lock and holds at once. A yes is
  refused as "busy" for at most 60 seconds; then the next writer takes the lock over. The age decides, not the process number: a number can belong to
  another program by then (FR-006, FR-008).
- Q: And a lock with a time in the future, because the clock was set back? → A: It is taken over too, when that is more than 60 seconds. Its writer, if it
  still lives, sees that the lock is no longer its own and writes nothing (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Withdrawn stays withdrawn (Priority: P1)

A person has the studio open twice, or the studio and the command line. They withdraw a consent in one of them. Whatever the other one writes
afterwards, and whenever it wakes up, the consent stays withdrawn everywhere.

**Why this priority**: a consent that comes back lets song content out against the person's last word.

**Independent Test**: two programs on one consent place; the second holds the old state; withdraw in the first; let the second write; try to send on
each way.

**Acceptance Scenarios**:

1. **Given** a program that read the consents and then slept for more than a minute, **When** the person withdraws in another one and the sleeper then
   writes, **Then** no send is possible without a new yes: on the command line, in the studio, with Claude Code.
2. **Given** two open windows with a Claude Code consent for the song, **When** the person withdraws in the first and presses **Send** in the second,
   **Then** the second asks first, and nothing was sent before the yes.
3. **Given** the same for a consent "for this session" in the second window, for the AI verbs with the Claude API, and for an approved song batch,
   **Then** the same holds.
4. **Given** a withdrawal, **When** the person says yes again in either program, **Then** the new consent counts in both.
5. **Given** answers about rights to imported material and marks of old imports, **When** the person withdraws every consent, **Then** the answers and
   marks are unchanged.
6. **Given** a withdrawal, **When** somebody opens its entry in the record, **Then** it holds no key, account, song name or folder path.
7. **Given** a consent of the command line and a withdrawal in the window, **When** the person runs `studio consent show`, **Then** the consent is
   shown as not recorded.

---

### User Story 2 - In doubt the program asks (Priority: P1)

The record of withdrawals is damaged, incomplete or can't be read. The program does not guess. It asks.

**Why this priority**: a wrong guess sends; a question costs one click.

**Independent Test**: damage, remove or lock parts of the record; try to send; say yes; send again.

**Acceptance Scenarios**:

1. **Given** a withdrawal that can't be read, or one missing between two others, **When** the person sends on a consent from before it, **Then** the
   question comes.
2. **Given** that, **When** the person says yes, **Then** the new consent counts, and the damaged part does not matter any more.
3. **Given** a record that can't be read at all at this moment, **When** the person sends, **Then** nothing is sent, and the message says that the
   withdrawals can't be read and that this is why no consent counts.

---

### User Story 3 - No program steps on another's write (Priority: P2)

Two programs store something about consents at the same time. Each write is either complete or refused; none removes the other's lock.

**Why this priority**: with story 1 a lost write can no longer bring a consent back; it could still lose a new yes, a rights answer or a mark of an
import.

**Independent Test**: a writer that loses its lock while it holds it; a third writer that waits.

**Acceptance Scenarios**:

1. **Given** a writer whose lock was taken over while it slept, **When** it wakes, **Then** it writes nothing, says that the store was busy, and
   leaves the other's lock alone.
2. **Given** a writer that ends in the usual way, **Then** its own lock is gone and the next one gets in at once.
3. **Given** two writers that wait at the lock of a program that died, **When** both find it too old, **Then** one takes it over and the other writes
   after it or says that the store is busy; the lock of a third writer that came meanwhile stays.
4. **Given** a write that did not happen, **When** the program answers, **Then** it reports the failure and does not say that the consent was stored or
   withdrawn.

---

### User Story 4 - Withdraw on the command line (Priority: P2)

A person works on the command line, or on a computer without a window. They take back every consent with one command and read what was withdrawn.

**Why this priority**: today a consent can only be taken back in the window. The withdrawal itself is story 1.

**Independent Test**: give each kind of consent, run the command as a person does, read its answer, try to send on each way.

**Acceptance Scenarios**:

1. **Given** consents of each kind, **When** the person runs `studio consent withdraw`, **Then** no question comes, the answer names each kind that
   was withdrawn, and no way sends without a new yes, in an open window neither.
2. **Given** a place where the withdrawal can't be stored, **When** they run it, **Then** the answer says that the withdrawal was not stored and why, which
   consents were removed all the same and which still count, and the command ends with an error.
3. **Given** a withdrawal that is stored and an old entry that can't be removed from its file, **Then** the answer names that entry and says that an
   older version of the program could still use it.
4. **Given** no consent at all, **Then** the command says so and ends without an error.

### Edge Cases

- Two withdrawals at the same moment: both are kept.
- The clock of the computer is set back or forward between yes and withdrawal: no effect.
- A yes is clicked while another program withdraws: a withdrawal that is stored after the click wins, however late the consent is written. One that was
  stored before the click does not touch it.
- The person deletes the record of withdrawals by hand, or restores an old backup of the folder: consents that were given after a withdrawal show that
  some are missing, and then no consent in the same file counts. A consent from before every withdrawal can't show it. This stays a limit
  (Assumptions). The same holds when the folder is replaced by a plain file.
- A program died while it held the store: its lock is taken over after 60 seconds, by one waiting program only, whatever the lock says, also one of an
  older version. A lock whose time lies more than 60 seconds in the future (the clock was set back) is taken over as well. A withdrawal waits for none
  of this. Where the system can't give programs a
  shared lock, the old lock stays, and every yes is refused as "busy" until the lock file is removed by hand; withdrawals need no lock.
- An older version of the program removes an old lock in its own way and can still take a new one away; both programs have to be of this version.
- An older version of the program: it doesn't know the record. What it writes counts here as given before every withdrawal. What it sends itself can't
  be stopped here.
- A folder that never had a withdrawal: nothing is read, written or created, and all files stay as they are today.
- The computer loses power during a withdrawal: the withdrawal is either there whole or was never confirmed to the person.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every withdrawal by the person, and every closed gap (FR-005), MUST be kept as an entry of its own, with its place in the order, what it
  covers, where it was made and the time. No program MUST ever change, replace or remove an entry.
- **FR-002**: A consent MUST count only when no withdrawal that covers it came after it. This MUST hold for every kind: AI provider ("always" and
  "this session"), the songs' consents for the AI verbs with the Claude API, those for Claude Code, approved song batches, and the mock and replay
  consents of the command line.
- **FR-003**: "After" MUST be decided by the order of the withdrawals and not by a clock. A consent MUST note the last withdrawal there is when
  the person says yes. The number is read before the program waits for any lock, and not read again.
- **FR-004**: Every program MUST look at the withdrawals before each send, not only at its start. A connection that is open MUST obey a withdrawal
  that another program made.
- **FR-005**: When it can't be known whether a withdrawal came after a consent, the consent MUST NOT count. A new yes MUST count again, unless the
  withdrawals can't be read at all. When entries are missing at the end, the program MUST first close the gap with an entry that covers everything
  before. A withdrawal that came after that yes MUST still win.
- **FR-006**: Storing a withdrawal MUST NOT wait for a lock and MUST NOT fail because another program is writing consents. The program MUST tell the
  person that a consent was withdrawn only after the entry is safely stored. A withdrawal that could not be stored MUST still count in the program
  where it was made, for what it covers, until a new yes there. The consents that it covers MUST then still leave the shared consent file, as before
  this feature.
- **FR-007**: A consent without a note, from an older version or an import, MUST count as given before every withdrawal. Without any withdrawal it
  MUST count as today.
- **FR-008**: A writer of the shared consent file MUST check that the lock is still its own before it puts its file in place and before it removes the
  lock. When it is not, it MUST write nothing, leave the lock alone and report that the store was busy. Looking at a lock and removing it MUST be one
  step for all programs, so that no waiting writer can remove the lock that another has just taken.
- **FR-009**: As long as no withdrawal exists, no stored file MUST change by one byte compared with today.
- **FR-010**: The person's answers about rights to imported material and the marks of old imports MUST stay as they are; a withdrawal does not cover
  them.
- **FR-011**: An entry MUST NOT hold a key, an account, a song's name or a folder path.
- **FR-012**: The command `studio consent show` MUST show a withdrawn consent as not recorded. The only new command is that of FR-015.
- **FR-013**: The documents that describe the consent place MUST name the record of withdrawals and what is done in doubt. The passages for
  the person MUST wait for the owner's yes and join together with the messages of MG-4353.
- **FR-014**: The tests MUST use a place of their own, contact no provider and start no real Claude Code.
- **FR-015**: The command `studio consent withdraw` MUST take back every consent of its consent place, the same as **Revoke all**. It MUST ask no
  question, need no song, contact nobody and never give a consent.
- **FR-016**: Its answer MUST name each kind that was withdrawn, with the number where it is known, and everything that could not be stored or
  removed, with the reason. When the withdrawal could not be stored, it MUST say so, name what was removed all the same and what still
  counts, and end with an error. It MUST NOT show a
  key, an account, a song's name or a full folder path.

### Key Entities

- **Withdrawal**: number in the order; what it covers (everything, Claude Code, or one provider with address and model); studio or command line; time.
- **Consent**: as today, plus the number of the last withdrawal known when it was given.
- **Consent place**: the folder with the shared consent file; the withdrawals lie beside it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the two-program test 0 of 5 ways send after the withdrawal without a new yes: command line, provider in the studio, AI verbs, Claude
  Code, song batch.
- **SC-002**: After a new yes 5 of 5 ways send again, in both programs.
- **SC-003**: In 4 of 4 cases of doubt (damaged, missing in the row, fewer than a consent knows, unreadable) no old consent counts.
- **SC-004**: 100 withdrawals by two programs at the same time leave 100 entries with 100 different numbers.
- **SC-005**: A writer that lost its lock changes 0 bytes and removes 0 locks of others.
- **SC-006**: Without a withdrawal 0 changed bytes in every stored file, compared with the version before.
- **SC-007**: After `studio consent withdraw` 0 of the 5 ways of SC-001 send without a new yes; the command asks 0 questions; in 2 of 2 cases of a
  failed write its answer names what was not stored.

## Assumptions

- **One rule** for MG-4365, MG-4353 and MG-4337: [contracts/consent-rule.md](contracts/consent-rule.md). **Order of building**: this feature first;
  MG-4353 (what the buttons cover and say, a new yes works) second; MG-4337 (the account) third. Best as one group with one gate.
- The three buttons of today write withdrawals: **Revoke consent** for its provider, address and model; **Revoke all** for everything; **Withdraw
  consent** for Claude Code. The messages for the person, and stopping what runs, are MG-4353.
- The program's own undo, when connecting to Claude fails half-way, is no withdrawal by the person: it only takes its own new entry away again, as
  today.
- A request that is on its way in another program ends there. Its answer is kept there. Only the next send is refused.
- A window that was started with a settings file of its own has a consent place of its own, as today. A withdrawal counts for its place. A song batch
  approved in one place and run in another asks again when the two places know different numbers of withdrawals.
- Limits that stay, named in the guide: deleting or restoring files by hand; older versions of the program.
- The command line gets the command `studio consent withdraw` (the lead, 2026-12-23). It has no choice of a single provider: everything is the
  stricter and simpler way. A single one can be taken back in the window.
- The command doesn't stop a request that is on its way in another program, and says so.
- Approvals of song batches lie in the folders of the batches. The command covers them all, but can't count them. A withdrawal that can't be kept
  can't end them for other programs or after a restart, because nobody knows their folders.
- MG-4321 stays open for the other things that two windows overwrite in the Claude Code settings: limits, cap and the count of calls. The texts of the
  consent questions are not touched. MG-4440 (a new song and its consent) reads the same consents and must use the same rule.
- Which public page names this behaviour: `docs/cli/README.md`, section Consent, and `docs/guides/privacy-security.md`. Both change (FR-013).
