# Feature Specification: MG-5234 The studio can start with a profile of its own

**Feature Branch**: `feat/mg-5234-startup-own-profile` (spec directory `5234-mg-5234-studio-profile-switch`)

**Created**: 2026-12-27

**Status**: Draft

**Input**: User description: "MG-5234: The studio can start with a profile of its own, and the startup tests use it. A
command-line switch (`--profile <folder>`) gives the studio its own settings file, recent songs, app data, song folder
default and credential store; it refuses a folder it can't use and never falls back to the person's own places; the own
credential store is never the computer's one. Every test and package check that starts midigenesis_studio uses it, a guard
finds one that doesn't, and a test proves a start leaves the person's places unchanged, judged against a stand-in for the
person's folders. Overlap with MG-4831 (closed key store in tests) is named."

**Why now**: The startup tests start the real studio program. On a developer's computer the program then works with that
person's own things: it reads the stored Claude key, reads and writes their settings, and puts the test's song at the top of
their recent songs. On 2026-12-27 all eight places of the owner's recent-songs list named test songs.

## Words used here

- **The person's places**: everything the studio keeps for the person who uses the computer: the settings, the recent
  songs, the consent record, the name list, the app data folder (recovery file, library, call record, audits, transcripts,
  key ledger, kept plans, sound font list, rights records), the suggested folder for new songs, and the computer's key
  store. As folders, for the refusal of FR-004, these are exactly: the two app data folders, the folder of the settings
  file and of the consent record, and `MidiGenesis` in the person's documents. The rest of the documents is not one of
  them: a profile may lie elsewhere in the documents.
- **Own profile**: one folder that holds all of these for one studio start, in place of the person's places. Keys are the
  exception: they are kept in memory only.
- **Starter**: a test, a package check or a build script that starts the studio program.
- **Stand-in person**: made-up folders, settings, recent songs and keys that a test uses in the place of the person's
  places.

## Clarifications

### Session 2026-12-27

Autonomous run: documented, reversible defaults under the owner's standing instruction; nobody was asked.

- Q: Where does an own profile keep a key the person enters? → A: In memory only, for that run. It is gone when the studio
  closes, and the window says so.
- Q: Does an own profile also move the suggested folder for new songs, which is in the person's documents? → A: Yes, to a
  `songs` folder in the profile, so a test that makes a song doesn't write into the person's documents. A folder that the
  person picks themselves is used as picked.
- Q: What happens with an option that looks like the switch but is misspelt (`--profiles x`)? → A: It is refused with exit
  code 2. The studio ignores other unknown options as before.
- Q: How does the profile show in the window without changing the window title, which other checks read? → A: As a lasting
  note in the status bar, with the full folder as its tooltip and accessible description.
- Q: Do the starts that are meant to fail (`gui.studio_missing_runtime`: a missing library, a missing plug-in) use the
  switch too? → A: Yes. If such a start ever succeeds by mistake it must not reach the person's places either.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A test start leaves the person's things alone (Priority: P1)

A developer runs the tests on the computer they also make music on. Afterwards their settings, recent songs, stored keys and
app data are exactly as before, and no test has read their stored key.

**Why this priority**: This is the fault that happened: the tests changed the owner's recent songs and read the stored key.

**Independent Test**: Give a stand-in person settings, recent songs, app data and a stored key; start the studio with an own
profile; compare every place of the stand-in person before and after.

**Acceptance Scenarios**:

1. **Given** a stand-in person with settings, recent songs, app data, a consent record and a stored key, **When** the studio
   starts with an own profile, shows its window, opens a song folder and closes, **Then** every file and setting of the
   stand-in person is the same as before, none was added, and their key store was asked nothing.
2. **Given** the same stand-in person, **When** the studio starts without an own profile, **Then** the comparison reports
   changes (so the comparison can see them).
3. **Given** any starter in the repository, **When** it starts the studio, **Then** it gives the studio an own profile.

---

### User Story 2 - A new starter without the switch is found (Priority: P1)

A developer adds a test that starts the studio and forgets the switch. The test run is red and names the file and the line.

**Why this priority**: Without it the fault comes back with the next new test.

**Independent Test**: Run the guard on planted copies: one start without the switch, and one new file that names the program
and is not known to the guard.

**Acceptance Scenarios**:

1. **Given** the repository as it is, **When** the guard runs, **Then** it passes and says how many starts it looked at.
2. **Given** a planted start without the switch, **When** the guard runs, **Then** it fails and names the file and the line.
3. **Given** a planted new file that names the studio program and that the guard does not know, **When** the guard runs,
   **Then** it fails and names the file.
4. **Given** a planted place in the studio's source that takes one of the person's folders, settings or key store directly,
   **When** the guard runs, **Then** it fails and names the file and the line.

---

### User Story 3 - A person tries the studio with a separate profile (Priority: P2)

A person starts the studio with `--profile <folder>` to try something without touching their own settings. The window says
that it runs with its own profile and that keys entered here are forgotten when it closes. A second start with the same
folder finds the settings and recent songs of the first.

**Why this priority**: The switch is a public option of the program, so it must be clear and useful to a person as well.

**Independent Test**: Start twice with the same folder: the second start lists the song the first one opened, and holds no
key.

**Acceptance Scenarios**:

1. **Given** a folder that does not exist yet, **When** the studio starts with it, **Then** the folder is made and the window
   shows that an own profile is used, with the folder's name.
2. **Given** a profile in which a song was opened, **When** the studio starts again with it, **Then** the recent songs show
   that song.
3. **Given** a key entered in an own profile, **When** the studio is closed and started again with the same folder,
   **Then** no key is there, and no file in the folder holds the key.
4. **Given** an own profile, **When** the person looks at any place where a key is entered, stored, chosen, removed or
   explained (the Connect Claude window, the AI settings, the Models panel, the provider studio, the guided tour, the
   status messages), **Then** the text says that the key is in the studio's memory and is forgotten when it closes, and no
   text names the computer's key store. Without an own profile the same texts are as before.
5. **Given** a folder in the person's documents that is neither their `MidiGenesis` folder nor holds it, **When** the studio
   starts with it, **Then** it is used.

---

### User Story 4 - A folder that cannot be used is refused (Priority: P1)

A person or a test gives a folder that cannot be used. The studio does not open; it says which folder and why, and nothing of
the person's is read or written.

**Why this priority**: A silent fall-back would bring back the fault exactly when the switch was meant to prevent it.

**Independent Test**: Start with each kind of unusable folder and look at the exit code, the message and the stand-in person.

**Acceptance Scenarios**:

1. **Given** the switch without a folder, with an empty one, twice, or misspelt with the same beginning, **When** the studio
   starts, **Then** it opens no window, says what is wrong and ends with exit code 2.
2. **Given** a path that is a file, that cannot be made, or in which nothing can be written, **When** the studio starts,
   **Then** the same.
3. **Given** a folder whose profile would lie in one of the person's places, **When** the studio starts, **Then** the same.
4. **Given** the stand-in person's places as they are, **When** a start ends with any of these refusals, **Then** those places
   are unchanged and their key store was asked nothing.
5. **Given** a switch written with other capitals or with more letters (`--Profile x`, `--profiles x`, `--profile-dir=x`),
   **When** the studio starts, **Then** it is refused as misspelt; the same word as the folder of `--workspace` or
   `--monitor` is a folder's name and is not refused.

### Edge Cases

- The switch together with the other start options (`--smoke-test`, `--smoke-window`, `--smoke-offer-pending`, `--shell`,
  `--workspace`, `--monitor`): it holds for all of them, in any order.
- A folder name with spaces or non-English letters: works.
- A relative folder: taken from the folder the program was started in.
- A folder that is a link to one of the person's places: refused, because the place it leads to counts.
- The folder is deleted while the studio runs: saving settings fails as it does today for a settings file that cannot be
  written; the person's places are still not used.
- A damaged settings file in the profile: handled as a damaged settings file is today, in the profile's folder.
- Two studios with the same profile at once: as two studios of one person today; nothing new is promised.
- Environment variables that name the consent record or the name list: in an own profile the profile's own files are used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST accept `--profile <folder>` and `--profile=<folder>`, and then use that folder for its
  settings, recent songs, consent record, name list, app data and suggested folder for new songs, for the whole run and in
  every window and panel.
- **FR-002**: With an own profile the studio MUST NOT read or write any of the person's places.
- **FR-003**: With an own profile the studio MUST keep keys in memory only, for that run. It MUST NOT ask the computer's key
  store anything, and MUST NOT write a key to a file.
- **FR-004**: The studio MUST refuse to start when the switch has no folder, has an empty one, is given twice or is
  misspelt: any option that begins with `--profile`, in capital or small letters, and is not one of the two forms of FR-001
  exactly as written there. The words after `--workspace` and `--monitor` are folders and are not looked at. It MUST also
  refuse when the folder is not a folder, cannot be made or cannot be written to, and when the profile or one of its
  folders is, holds or lies in one of the person's places as defined above. For that comparison links are resolved, and on
  Windows and macOS capital and small letters are the same.
- **FR-005**: A refusal MUST open no studio window, MUST name the reason and the folder on the error output, MUST end with
  exit code 2 and MUST happen before anything of the person's places is read or written. In a normal start (not a smoke
  start) the person also sees the message in a message box. There is no fall-back to the person's places.
- **FR-006**: While an own profile is used, the window MUST show it all the time in a lasting status-bar note: that an own
  profile is used, the folder's name (the full folder as tooltip and accessible description), and that keys entered here are
  forgotten when the studio closes. The window title MUST stay as it is.
- **FR-007**: Without the switch the studio MUST use the same places as before this feature.
- **FR-008**: Every starter in the repository MUST start the studio with an own profile in a scratch folder of its own:
  the four `studio.startup*` tests and the new one of this feature, `release.offline_smoke`, `release.offline_pre_acceptance`, the three starts of
  `gui.studio_missing_runtime`, the package check's start, and the package starts of the Linux and macOS builds.
  The check that nothing is contacted before the person accepts (`release.offline_pre_acceptance`) MUST start with a profile
  in which an earlier session accepted, and MUST show that this stored choice is read.
- **FR-009**: A guard test MUST fail, naming file and line, when a starter starts the studio without the switch, and MUST
  fail for a file that names the studio program and that it does not know. Planted cases in the test itself MUST show both.
- **FR-010**: The same guard MUST fail when the studio's source takes one of the person's folders, settings or the
  computer's key store other than through the one place that knows the profile, in the window's code, the code below it and
  the code that keeps songs and the consent record. A planted case MUST show each way of asking that is looked for.
- **FR-011**: A test MUST show FR-002 against a stand-in person, never against the real person's places, with the same
  start code that the program uses. It MUST also show that the comparison sees a start without the switch.
- **FR-012**: With an own profile every text about a key (User Story 3, scenario 4) MUST name the studio's memory as the
  place and say that it is forgotten when the studio closes; none may name the computer's key store. One text is an
  exception and waits for the owner's yes, because it is what the person agrees to: the consent sentence of the Connect
  Claude window. Until then it stays as it is, word for word. With the yes it follows this rule too; with a no the note of
  FR-006 is put directly below it. Without the switch all these texts MUST be the same as before, byte for
  byte, and a test MUST show it. The guard MUST fail for a new text that names the computer's key store without this rule, and a planted case MUST show it.
- **FR-013**: The guide for people who build the program and the check of a finished build MUST say that every start of a
  built studio, by hand or by a script outside the repository, uses `--profile` with a scratch folder.
- **FR-014**: In a test program that has neither an own profile nor a stand-in person, the folder that the studio suggests
  for new songs MUST be a folder of that test program, never the person's documents. A test MUST show it.

### Key Entities

- **Own profile**: the folder, the places in it (settings, recent songs, consent record, name list, app data, songs), and
  the key store in memory.
- **Refusal**: the reason, the folder as the person gave it, exit code 2.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a start with an own profile that opens a song, 0 of the stand-in person's files and settings differ, 0
  are new, and their key store received 0 requests.
- **SC-002**: All starters in the repository (100%) use an own profile, and the guard says the number.
- **SC-003**: Taking the switch out of any one starter turns the guard red.
- **SC-004**: Every kind of unusable folder of FR-004 ends with exit code 2 and a message that names the reason; 0 of them
  opens a window.
- **SC-005**: Without the switch, all present studio tests pass unchanged.
- **SC-006**: In a window with an own profile and a stored key, 0 of all its texts name the computer's key store.
- **SC-007**: The builders' guide has the rule of FR-013, and the check of a finished build that holds the studio prints it
  each time.

## Not in this feature

- Repairing the owner's recent-songs list. The owner decides about that file.
- Test programs that build a studio window inside the test (they already have a store of their own), and the computer's key
  store in those tests: MG-4831.
- The command-line programs (`midigenesis`, `midigenesis_ws`, the MCP servers). They get no `--profile`. Their check of a
  studio session still reads the person's key ledger.
- Starts outside the repository: the check of a finished build in the builders' folder, scripts of the people who build,
  and a studio started by hand. The guard cannot see them; FR-013 gives the rule, and their owners change them.
- The computer's folder for temporary files. The studio's work files there (the work folders of a Claude Code call, its
  stored help text, checks of an archive or a backup) hold nothing of the person's settings, and are taken away again or
  belong to a program file, not to a person. The shared lock and reading of the Claude Code usage are there on purpose: all
  programs of one sign-in must see them, or the usage limit is overrun.
- The computer's own encryption for audits and transcripts. It uses the Windows account to encrypt a file, stores nothing,
  and the file itself is in the profile. Such a file can only be read by the same Windows account, as today.
- Things that belong to other programs: the sign-in of the Claude Code program, the server
  settings of LM Studio, the computer's settings for motion and colours, and the window toolkit's own memory of the last
  folders used in a file dialog. An own profile doesn't change them.

## Assumptions

- Keys in memory only is the safest choice for a profile that is often a scratch folder; a key file would be a plain-text
  key (reversible default).
- The switch is documented in the quickstart guide beside `--workspace` and `--monitor`.
- **Overlap with MG-4831** (commit 83560a87fd, not on main): it closes the computer's key store for test programs in a test
  run and says the studio window "has no switch for the test key store and gets none". MG-5234 doesn't add a switch for a
  test key store either: an own profile has its own store for a person as well as for a test, and holds outside a test run
  too. Both change the same function that picks the key store; an own profile is asked first, then MG-4831's rule. Neither
  needs the other.
- No predecessor is needed.
