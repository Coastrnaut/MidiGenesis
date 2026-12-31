# Feature Specification: A setting says where new songs are saved

**Feature Branch**: `feat/mg-5250-new-song-folder-setting`
**Created**: 2026-12-27
**Status**: Draft
**Input**: MG-5250. New song with AI always saves in Documents\MidiGenesis. On a computer whose Documents folder is synced (OneDrive), a song is then copied while it is still being written. There is no choice and no warning before. One setting shall name the folder, and both ways of making a song shall use it.

## Background: what was read

- The page **New song** fills in Documents\MidiGenesis. The person can choose another folder there, for this one song.
- **New song with AI** saves in Documents\MidiGenesis without naming the folder first. A song opened from an AI batch goes there, too.
- The program knows folders of OneDrive, Dropbox, Google Drive, iCloud Drive and Box by their names, and network shares. It warns on the page New song, and once when a song in such a folder is opened.
- The whole reading is in the lead's report on songs in synced folders (27 December 2026), item A.

## Clarifications

### Session 2026-12-27

Unattended run. "Lead" marks the lead's order of this day; the others are the recommended, reversible defaults.

- Q: Does the default change when Documents is synced? → A: No (ledger AC-2). The program only suggests another folder; the person decides.
- Q: Which folder is suggested? → A: `MidiGenesis Songs` in the person's own user folder, for example C:\Users\<name>\MidiGenesis Songs. When that place is synced or a network share as well, no folder is suggested, only the advice to choose one.
- Q: The studio runs with a profile of its own (MG-5234) whose folder is synced. Which folder is suggested? → A: None (lead, 2026-12-28). The user folder is the person's, and such a studio proposes nothing outside its profile. The warning stays.
- Q: Are existing songs moved? → A: Never (lead). The setting's text says so.
- Q: Where is the setting? → A: Settings, section Advanced, "Folder for new songs".
- Q: Does choosing another folder on the page New song change the setting? → A: No. It counts for this one song, as today.
- Q: A new-song draft was kept with the old default, then the setting was changed. → A: A folder that the person chose stays. A folder that had only been filled in follows the setting.
- Q: Which other ways of making a song folder use it? → A: A song opened from an AI batch, because it uses the folder of New song with AI today. Importing an archive and a command-line program ask for the folder themselves and stay as they are.
- Q: Is the folder typed or picked? → A: Picked in the system's folder window, and shown as text. So it is always a full path.
- Q: Is a folder made when it is set? → A: No. The check only looks whether the folder, or the nearest folder above it that exists, is there and is a folder. The folder is made with the first song, as today.
- Q: Does opening a song from an AI batch warn, too? → A: No new text there. The folder is named in the message that the song was saved, as today; the warning is on the setting's page.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One setting for both ways (Priority: P1)

A person names the folder for new songs once. From then on the page New song offers it, New song with AI saves there, and so does a song opened from an AI batch.

**Why this priority**: it is the gap itself. Without it, New song with AI always goes to the synced folder.

**Independent Test**: set the folder, make a song each way, and look where the three songs are.

**Acceptance Scenarios**:

1. **Given** the setting names a folder, **When** the page New song opens without a kept draft, **Then** its location is that folder.
2. **Given** the setting names a folder, **When** a song made with New song with AI is applied, **Then** it is saved in a new folder inside it.
3. **Given** the setting names a folder, **When** a song of an AI batch is opened, **Then** it is saved in a new folder inside it.
4. **Given** nothing was ever set, **When** a song is made either way, **Then** it goes to Documents\MidiGenesis, as before.
5. **Given** the window New song with AI is open, **When** the setting is changed before the song is applied, **Then** the song is saved in the newly named folder, and the window names that folder.
6. **Given** a folder is set, **When** the studio is closed and opened again, **Then** the setting still names it.
7. **Given** songs exist in the old folder, **When** the setting is changed, **Then** no file in the old folder is changed, moved or deleted, and the recent songs still open them.

---

### User Story 2 - A synced folder is named before, and another one is suggested (Priority: P1)

A person whose Documents folder is synced sees it before a song is made, with one button for a folder that isn't synced.

**Why this priority**: a song in a synced folder can lose work; the person can't know this alone.

**Independent Test**: with Documents inside a folder named OneDrive, open the setting, the page New song and New song with AI.

**Acceptance Scenarios**:

1. **Given** the folder for new songs is in a synced folder, **When** the setting is shown, **Then** it says so, names the suggested folder, and one press sets it.
2. **Given** the same, **When** the page New song shows its location, **Then** the warning of today is there, and one press fills in the suggested folder for this song only.
3. **Given** the same, **When** New song with AI shows its preview, **Then** the window names the folder, says that it is synced, and says where to change it, before anything is sent.
4. **Given** the folder isn't synced, **When** any of the three is shown, **Then** there is no warning and no suggestion.
5. **Given** the user folder is synced as well, **When** the setting is shown, **Then** there is the warning without a suggested folder.
6. **Given** the studio runs with a profile of its own in a synced folder, **When** the setting or the page New song is shown, **Then** there is the warning, the default folder is the one in the profile, and nothing of the person's is suggested.
7. **Given** a warning is shown, **When** the person goes on, **Then** nothing is refused and no question comes.

---

### User Story 3 - A folder that can't be used costs nothing (Priority: P2)

A person has set a folder on a drive that isn't connected now.

**Why this priority**: with a free choice of folder this becomes possible; a paid song must not be lost over it.

**Independent Test**: set a folder that can't be made, make a song each way, then set a good folder and save again.

**Acceptance Scenarios**:

1. **Given** the folder can't be used, **When** New song with AI shows its preview, **Then** the window says so before anything is sent.
2. **Given** the AI's song arrived and the folder can't be made, **When** it is applied, **Then** the text names the folder, the song stays in the window, and nothing is sent again.
3. **Given** that, **When** the person sets a good folder and presses Save the song, **Then** the song is saved there without a new request.
4. **Given** the folder can't be used, **When** a person tries to set it in the settings, **Then** it isn't stored, the reason is shown, and the earlier folder stays.

### Edge Cases

- The setting holds an empty text or a path that isn't a full one, for example after an edit by hand: the default is used, and the setting's page says so.
- The set folder doesn't exist yet: it is made with the first song, not before.
- The set folder was deleted since: it is made again with the next song, as the default folder is today.
- The folder is itself a song: it isn't stored as the folder for new songs, because a song inside a song would confuse backups and archives.
- A kept draft from before this feature with Documents\MidiGenesis: it follows the setting. With any other folder: it stays.
- Two windows of the studio are open: the folder is read again each time it is used, so both use the newest value. New song with AI shows it again when the person comes back to that window. A program that changes the setting while the person stays in the window isn't noticed before the song is saved; the text after saving names the folder.
- The song couldn't be saved for another reason than the folder (another song folder was opened in the studio meanwhile, or the reply isn't a chart): the window says why and keeps the AI's answer, as before this feature. It doesn't offer to save again, because another folder can't help.
- Documents can't be found on this computer: the page New song leaves the location empty as today; New song with AI names the problem and saves nothing.
- A name such as "OneDrive - Company": known as synced today, and here by the same rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One stored setting MUST name the folder for new songs. The page New song, New song with AI and the opening of a song from an AI batch MUST all take the folder from it, at the moment they use it.
- **FR-002**: Without a stored value the folder MUST be Documents\MidiGenesis, as before this feature (except FR-013).
- **FR-003**: Settings MUST have the entry "Folder for new songs" in the section Advanced. It MUST show the folder in use and let the person pick another one in the system's folder window and go back to the default. It MUST be reachable and usable by keyboard alone, and found by the settings search.
- **FR-004**: The setting MUST be stored only on this computer, with the program's other settings. The folder's path MUST NOT be sent to any AI or written into a song.
- **FR-005**: A folder MUST NOT be stored when it isn't a full path, when it is a song's folder, or when neither it nor any folder above it can be found. Setting a folder MUST NOT make one. The reason MUST be shown, and the earlier folder MUST stay.
- **FR-006**: No existing song or folder MAY be moved, changed or deleted by this feature. The setting's page MUST say that songs made before stay where they are.
- **FR-007**: When the folder for new songs is synced or a network share, the setting's page, the page New song and the window New song with AI MUST each say so before a song is made. All MUST judge by the same rule as today's warning.
- **FR-008**: When a folder is synced or a network share, the setting's page and the page New song MUST suggest `MidiGenesis Songs` in the person's user folder with one button, unless that place is synced or a network share as well (except FR-013). On the setting's page the button stores it; on the page New song it fills in the location for this song only. Nothing MAY be chosen without that press.
- **FR-009**: The window New song with AI MUST name the folder where the song will be saved, from the preview on, and keep it true when the setting changes, also when another window of the studio changed it and the person comes back.
- **FR-010**: When the folder can't be used (it isn't a folder, or neither it nor any folder above it can be found), the window New song with AI MUST say so before a request is sent. A song that arrived MUST stay in the window when the folder is the reason that it can't be saved, and saving it again after a change of the setting MUST need no new request. When the reason is another one, the window MUST NOT advise another folder.
- **FR-011**: A folder that the person chose on the page New song MUST stay in the kept draft and MUST NOT change the setting. A folder that was only filled in MUST follow the setting.
- **FR-012**: A stored value that can't be used as a path MUST NOT stop a song: the default is used, and the setting's page says so.
- **FR-013**: With a profile of its own (`--profile`, MG-5234) the default MUST be the songs folder of the profile, and neither the setting's page nor the page New song MAY suggest a folder outside the profile. The warning of FR-007 stays. Without such a profile nothing changes.

### Key Entities

- **Folder for new songs**: one full path on this computer, or nothing (then the default). Each new song gets its own folder inside it.
- **Suggested folder**: a place that isn't synced, offered when the folder in use is.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After one change of the setting, 3 of 3 ways of making a song save in the named folder. When one way ignores the setting, a named test turns red for exactly that way.
- **SC-002**: Without a stored value, all three ways save exactly where they did before.
- **SC-003**: With a synced Documents folder, the person sees the warning in 3 of 3 places before a song is made or anything is sent, and reaches a folder that isn't synced with one press on the setting's page.
- **SC-004**: Over all tests, 0 files in the old folder are changed when the setting changes.
- **SC-005**: A song that arrived and couldn't be saved is saved after a change of the folder with 0 further requests.

## Assumptions

- A folder counts as synced by its name, as today. A synced folder with another name isn't noticed.
- The person's user folder itself is usually not synced; OneDrive syncs Documents, Desktop and Pictures inside its own folder.

## Out of scope

- Moving songs, a song used on two computers, and a key file in a synced folder (items B and C of the report).
- The folder of a recovery copy, of exports and of saved answers.
- The folder of the AI batches themselves; it is in the program's own data and isn't synced.
