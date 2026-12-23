# Feature Specification: MG-4128 Opening or importing a song names its recorded provider when it isn't set up here

**Feature Branch**: `fix/studio-faults`
**Created**: 2026-12-22
**Status**: Draft
**Ledger**: MG-4128, an unmet promise found by the re-check of MG-3308 (C:/GIT/MidiGenesis-tmp/rechecks/MG-3308.md, G1 and
G2). The promise is MG-483's "missing profile actionable on import".

**Confirmed on fb5dd0b012** (by reading): the New Song wizard stores the provider choice with the song, but nothing in the
program reads it back, and a refusal for an unknown kind repeats the stored kind text. The places in the code are in
plan.md, "Code facts".

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which branch's choice is read when a song opens? → A: That of the branch the studio shows, or of the main branch when that one has none (added 2026-12-23: since MG-4350 a song can open on a draft, and a draft starts without a recorded choice); on the command line, the main branch, which is the branch the wizard writes.
- Q: Where does the studio show the notice? → A: As a warning in the studio's notifications (banner and list, key `song.provider`), and once in the status line. It stays with the window's song (see Session 2026-12-23).
- Q: Does a damaged choice show its stored text? → A: No. Only the error code (for example composer.provider.json) and the action; never the stored text.

### Session 2026-12-23

- Q: What happens to the notice when another song is opened in the same window? → A: That cannot happen (the lead's decision, 2026-12-23): a window belongs to one song folder; the notice names that song's choice and stays with it; opening a second folder in the same window is refused and leaves the notice as it was (FR-009, proved by the test backlog.mg_4128.fr009_one_song_per_window). The line that clears the notice when the opened song needs none is a safety line without a test (converge.md names it); for this reason planted-4128-keep, which removes that line, is not caught and is not counted among the caught plants (11 of 12). If MG-4349 or a later id lets a window change songs, the case comes back and must be tested there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Opening a song made with a provider I don't have (Priority: P1)

A musician opens a song that was made with a provider (for example a local model server at another address, or a
model they have not set up). The studio says which provider the song was made with (kind, address, model) and what to
do, and the song opens as usual. Nothing is contacted and the connected provider does not change.

**Why this priority**: without it the person does not know why the song's AI work stays offline or what to set up.

**Independent Test**: open such a song in the studio window (offscreen): a notice names kind, address and model and the
action; the song's music is shown.

**Acceptance Scenarios**:

1. **Given** a song whose recorded provider is not set up here, **When** it is opened in the studio, **Then** a notice
   names the provider's kind, address and model and says what to do, and the song is open with its music.
2. **Given** the same song, **When** it is opened, **Then** no connection is made and the provider settings are unchanged.
3. **Given** a song whose recorded provider is set up here, or that was made offline, **When** it is opened, **Then** no
   such notice appears.
4. **Given** a build in which the recorded choice is not read, **When** the check runs, **Then** it fails.

---

### User Story 2 - Importing an archive and the command line (Priority: P1)

After importing a song archive, and on the command line (song information and archive restore), the person is told the
same: which provider the song was made with and what to do.

**Why this priority**: an archive is how a song reaches another computer, where the provider is most often missing.

**Independent Test**: import an archive in the studio and restore it on the command line; both outputs name the provider.

**Acceptance Scenarios**:

1. **Given** an archive of such a song, **When** it is imported in the studio, **Then** the import message names the
   provider and the action.
2. **Given** the song folder, **When** the song information command runs, **Then** its text and machine-readable output
   name the recorded provider; **When** an archive is restored on the command line, **Then** the output names it too.

---

### User Story 3 - A damaged choice, and no secrets repeated (Priority: P2)

A damaged recorded choice is named as damaged and the song still opens. No message repeats key-like text found in the
kind, id or address of a recorded provider.

**Why this priority**: a damaged record must not block the song, and a message must never show a key.

**Independent Test**: open a song with a damaged choice; check messages for planted key-like text.

**Acceptance Scenarios**:

1. **Given** a song whose recorded choice cannot be read, **When** it is opened, imported or shown on the command line,
   **Then** the person is told it cannot be read and what to do, and the song opens.
2. **Given** a recorded choice whose kind holds key-like text, **When** any of the three readers refuses it, **Then** the
   refusal does not contain that text.

### Edge Cases

- No recorded choice (older songs, songs made without the wizard): nothing is said.
- Offline was chosen: nothing is said.
- The song opens on a draft without a recorded choice of its own: the choice of the main branch is named.
- The command line cannot read this computer's provider settings: it names the recorded provider and says that the
  studio checks whether it is set up.
- A legacy project file (no song folder): nothing is said.
- Opening a second song folder in the same window is refused (a window belongs to one song folder); the notice of the
  window's song stays as it was. A later id that lets a window change songs (for example MG-4349) brings back the case
  of removing the earlier song's notice, with its own test.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening a song in the studio MUST read the recorded provider choice of the branch it shows, or of the main branch
  when that branch has none.
- **FR-002**: When that provider is not set up on this computer, the studio MUST show a notice naming its kind, address,
  model and identifier and the action (set it up, or assign the work to another provider or offline).
- **FR-003**: The song MUST open as usual whatever the choice says.
- **FR-004**: Reading the choice MUST NOT contact any provider or change the connected provider or any setting.
- **FR-005**: The studio's archive import message MUST say the same about the imported song.
- **FR-006**: The song information command and the archive restore command MUST name the recorded provider in text and in
  machine-readable output, and say that the studio checks whether it is set up.
- **FR-007**: A damaged recorded choice MUST be named as unreadable, with its error code and the action, in all the
  places above, never with its stored text.
- **FR-009**: A window belongs to one song folder; the notice names that song's choice and stays with it; opening a second
  folder in the same window is refused and leaves the notice as it was. (Reworded 2026-12-23, lead decision: the earlier
  wording, removing the notice when another song is opened, cannot happen in one window; the line that would do it
  is a safety net without a test, see Clarifications.)
- **FR-008**: No refusal of the provider-choice readers may repeat text from a recorded kind, id or origin; notices name
  only fields of a valid reference.

### Key Entities

- **Recorded provider choice**: the provider kind, address, model and identifier the song was made with, stored with
  the song.
- **Provider notice**: what the person is told: nothing, not set up here, recorded (command line), or unreadable.

## Success Criteria *(mandatory)*

- **SC-001**: In 3 of 3 places (studio open, studio import, command line) a song with a recorded provider that is not set
  up here names kind, address and model; the studio places say it is not set up, the command line that the studio checks.
- **SC-002**: 0 connections and 0 setting changes while opening or importing.
- **SC-003**: The damaged choice is named in 3 of 3 places and the song opens.
- **SC-004**: 0 refusals contain planted key-like kind text.
- **SC-005**: Both planted builds (choice not read; raw kind text) are caught.

## Assumptions

- "Set up here" means the studio's provider profiles on this computer contain the recorded identifier.
- The command line does not read the studio's per-user provider settings; it names the recorded provider only.
- The notice is worked out when a song opens. Setting the provider up as it asks, or giving the roles another provider,
  does not clear it until the song is opened again, and a person cannot dismiss it for good or record a new choice; that
  is MG-4385 (reader W, 2026-12-23). FR-009 (the notice stays with the window's song) is not broken by it.
- The text of the action reuses the existing missing-profile wording (MG-483) so the person sees one wording.
- Tests use made-up providers at loopback or example addresses; no key is planted except a made-up key-like string.
