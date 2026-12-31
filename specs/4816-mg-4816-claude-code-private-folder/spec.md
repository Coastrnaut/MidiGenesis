# Feature Specification: Claude Code starts in a private folder without the user name (MG-4816)

**Feature Branch**: `feat/mg-4816-cli-folder-private`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "The temporary working folder of a Claude Code send has the user name in its path, and Claude Code can add that path to what it sends. Use a folder without the user name, readable and writable only by this user, removed after the call, on Windows, Linux and macOS. The factory route and the other starts of Claude Code need the same." (privacy)

## How it stands on main (2026-12-31)

Taken over onto main's newer route: the Ctrl+C steps (MG-4848), the stored settings (MG-4793) and the consent rules stay as they are, and each of the three starts (send, question to the program, usage report) gets the folder. The passage of the privacy guide still waits for the owner's yes (branch feat/mg-4816-guide-owner-yes).

## Clarifications

### Session 2026-12-25

- Q: What happens when no safe folder can be made? → A: Claude Code is not started and the person sees why. This is stricter than the first order (keep today's place); the lead accepted it.
- Q: Are the shared usage and turn files moved too? → A: No, they stay where every window finds them; their place is MG-4858.
- Q: Is a folder that another user could have prepared settings in acceptable? → A: No, it counts as not safe.
- Q: Does this cover instructions too, and the folders further up? → A: Yes: `CLAUDE.md`, `CLAUDE.local.md`, `AGENTS.md` and `.claude`, in the shared place and in every folder above it. Claude Code's documentation says that it loads such files from the folders above its working folder when it starts ([How Claude remembers your project](https://code.claude.com/docs/en/memory), read on 2026-12-25; not tried with the real program).
- Q: Is a place that only this user can write to preferred? → A: Yes, where the system has one whose path holds no user name (Linux, macOS). Windows has none.

### Session 2026-12-26

- Q: What does the person read when Claude Code is only being looked for and no folder can be made? → A: The reason, not "not found": in the studio, after "Find Claude Code", on the command line and in the usage report.
- Q: Does a batch go on when the shared place lies in a code repository? → A: No, it stops at the first song, because the same holds for every song.
- Q: Do the words of the system's own places count as the user name? → A: No. A user called "user" or "run" can start Claude Code on Linux.
- Q: Is the look for instruction files needed, when every start already tells Claude Code not to read them? → A: Yes, as a second protection: whether that covers all four names was not tried with the real program.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The folder's path tells nothing about the person (Priority: P1)

A person sends a request through Claude Code. Claude Code adds instructions of its own that can hold the path of its working folder. That path no longer holds the person's user name or lies in the person's own folder.

**Why this priority**: The user name is often a real name, and the send window can't show that it goes out.

**Independent Test**: A stand-in for Claude Code writes down the folder it was started in, for each kind of start.

**Acceptance Scenarios**:

1. **Given** Claude Code is chosen, **When** the studio sends a request, **Then** the stand-in's folder holds neither the user name nor the person's own folder in its path.
2. **Given** the same, **When** the studio asks Claude Code for its version, its options or the usage report, **Then** the same holds for each of these starts.
3. **Given** a song batch, **When** a song is sent, **Then** the same holds.

---

### User Story 2 - Nobody else can use the folder, and it does not stay (Priority: P1)

While Claude Code works for the person, no other user of the computer can look into its working folder or put something there. After the call nothing of it is left for the person to clean up.

**Why this priority**: The new place is shared by all users of the computer; without closed rights another user could read or plant files there.

**Independent Test**: Read the folder's access rights while it exists, and look for it after each kind of ending.

**Acceptance Scenarios**:

1. **Given** a started call, **When** its folder is inspected, **Then** only this user has access.
2. **Given** a call that succeeds, ends at its time limit or is cancelled, **When** it is over, **Then** its folder is gone.
3. **Given** two calls at the same time, **When** both run, **Then** each has a folder of its own.
4. **Given** Linux or macOS and a temporary place of the system that only this user can open, **When** a call starts, **Then** its folder lies in that place and not in the one that all users share.

---

### User Story 3 - No safe folder, no start (Priority: P2)

If no such folder can be made, Claude Code is not started, and the person reads why.

**Why this priority**: A silent return to the old place would send the user name after all.

**Independent Test**: Name a place where no folder can be made.

**Acceptance Scenarios**:

1. **Given** no folder can be made, **When** the person sends, **Then** nothing is started or sent, no call is counted, and the message names the reason.
2. **Given** the same in a song batch, **When** a song is due, **Then** the batch stops with that reason instead of failing song after song.
3. **Given** another user has put a `CLAUDE.md`, a `CLAUDE.local.md`, an `AGENTS.md` or a `.claude` folder into the place of the working folder or into a folder above it, **When** the person sends, **Then** nothing is started or sent, no working folder stays, and the message names the file.
4. **Given** no folder can be made, **When** the person lets the studio or a song batch look for Claude Code, **Then** it is not started and the person reads the reason, not that Claude Code was not found.

### Edge Cases

- The program is ended by force: its folder stays; the next start removes such folders when they are empty and older than a day. One with something in it stays until the person or the system removes it.
- The place, or a folder above it, holds settings or instructions for Claude Code (FR-009): it counts as not safe, also when they are the person's own.
- The disk keeps no access rights: it counts as not safe.
- The place, or a folder above it, holds a code repository: refused as before, and a song batch stops at the first song.
- A program that Claude Code started still runs in the folder when the call is over: the folder stays, and is treated like one left by force.
- The user name is also a word of the system's own place, for example "user" in `/run/user/1000`: it does not count as the user name there.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every start of Claude Code (a send, a song of a batch, the questions for version and options, the usage report) MUST use a new working folder whose path holds neither the user name nor the person's own folder.
- **FR-002**: Only the current user may have access to the folder, from the moment it exists.
- **FR-003**: The folder MUST be removed when the start is over, whatever its ending.
- **FR-004**: When no such folder can be made, Claude Code MUST NOT be started, no other place may be used, and the person MUST see the reason, also when Claude Code is only being looked for.
- **FR-005**: In a song batch such a refusal, or a refusal because of a code repository, MUST stop the batch.
- **FR-006**: The files that all windows share to take turns and to share usage MUST stay where they are.
- **FR-007**: The text and the command line that MidiGenesis sends MUST stay the same, byte for byte.
- **FR-008**: The guides MUST say where the folder is, who can open it and what happens without it. The passage of the privacy guide is a privacy text and waits for the owner's yes, on a commit of its own; until then the privacy guide says nothing about the folder, and only the command line guide names the refusal.
- **FR-009**: When a `CLAUDE.md`, `CLAUDE.local.md`, `AGENTS.md` or `.claude` lies in the place of the working folder or in any folder above it, Claude Code MUST NOT be started, and the message MUST name what was found.
- **FR-010**: Where the system has a place that belongs to this user alone and whose path holds no user name, the folder MUST be made there.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 4 of 4 kinds of start and for a song of a batch, the recorded path holds no user name.
- **SC-002**: After success, time limit and cancel, 0 folders of these calls remain.
- **SC-003**: The folder's access rights name exactly one user, the one who started MidiGenesis.
- **SC-004**: Without a folder, the stand-in is started 0 times.
- **SC-005**: For each of the 4 names in FR-009, the stand-in is started 0 times and 0 working folders stay.
- **SC-006**: In 4 of 4 places that look for Claude Code (studio, "Find Claude Code", song batch, usage report) the message names the reason.

## Assumptions

- The lead's order said to keep today's place if no safe one can be made. The chosen behaviour is stricter (FR-004); the lead accepted it on 2026-12-25.
- Claude Code still receives environment settings that hold the user name, because its sign-in is stored in the person's own folder. This feature does not claim that no detail about the computer goes out; MG-4815 tells the person.
- On Windows, and on Linux without a place of the user's own, another user could put instructions into the shared place between the check and the start, or while Claude Code runs. The remaining risk is reported, not closed: closing it needs a change of Claude Code's command line, which FR-007 rules out here.
- Any user of the computer can stop the use of Claude Code by putting such a file into the shared place; this is accepted, because a start would be worse.
- Where the shared usage files lie is MG-4858.
