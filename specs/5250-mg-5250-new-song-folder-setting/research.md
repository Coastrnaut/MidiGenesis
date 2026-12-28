# Research: A setting says where new songs are saved

Read on 2026-12-27 in the code of gate 11 (58ee83120f). No outside source was needed.

## Where songs get their folder today

- `QuickStartWizard` fills in Documents\MidiGenesis when no draft is kept (quick_start_wizard.cpp:149).
- `StudioShell::newSongFolder()` gives the same folder to New song with AI and to a song opened from an AI batch. Its other value is set by tests only.
- Import of a portable archive, duplicates and the command line ask for a folder or get one as an argument.

## Decisions

**One function in the window library.** Rationale: both users are windows and need the system's Documents folder. Alternative: a value handed from the main window to each: two copies can differ again, which is the fault.

**The folder is asked when a song is saved, not when a window opens.** Rationale: the window New song with AI can stay open for long; a paid song that could not be saved can then go to a new folder. Alternative: a fixed folder and a signal to change it: more code, same result.

**Suggested: `MidiGenesis Songs` in the user folder.** Rationale: always writable for this person, not inside Documents, easy to find. Alternatives: the local application data (hidden; people don't find their songs there); the drive's top folder (often not writable). With a profile of its own (MG-5234): no suggestion. Alternative: a folder in the profile, but that is as synced as the profile itself.

**A folder counts as synced by its name.** Rationale: the rule of MG-1315, used by the warning and the notice; two rules would disagree. Alternative: asking the cloud service or the file attributes: other results per service, and a network folder can hang.

**The page is in the section Advanced.** Rationale: storage is there; a new section for one entry isn't worth it.

**The kept draft notes which folder was only filled in.** Rationale: without it, a draft from yesterday would bring the synced folder back. The draft's own format stays; the note is a second value beside it.
