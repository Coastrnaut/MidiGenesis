# Feature Specification: Where a phrase came from (MG-3048)

**Feature Branch**: `feat/g-reports`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3048: "New capability provenance-audit: revision-provenance-record. AC-1: selected phrase shows lineage and declared references through export. AC-2: transformation history kept; closure verified. Oracle of each: planted run where it does not hold (test must reject)."

## Clarifications

### Session 2026-12-21

Decided with documented defaults under the standing rule for autonomous work.

- Q: What is a phrase that the musician can select? â†’ A: One track and a range of bars, given as `--track` and `--bars FROM-TO`, the way the merge command names them; no new object is stored (Assumptions).
- Q: Against what are a merge version's note counts taken? â†’ A: Against its first parent, the branch it was merged into; it is a step only when the phrase differs from every parent (FR-001, FR-002).
- Q: What happens to the export when the history is open or the record fails its own check? â†’ A: An open history is exported and says "open"; a record that fails its check is not written and the export is refused before any file is written (FR-006).
- Q: Which formats take the option? â†’ A: MIDI, MusicXML and package. The project file and the archive are the musician's own working files; the production folder is meant for a DAW (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the history of one phrase and take it along with an export (Priority: P1)

A musician selects a phrase: one track and some bars. They want to know which versions of the song made it what it is,
who made each of those versions (the person, a model or a tool), and which outside references they declared for the song.
They run `studio song lineage` for the phrase and read the list. When they export the song they ask for the same record,
and it is written beside the song file, so that whoever gets the file can see it too.

**Why this priority**: It is AC-1.

**Independent Test**: Make a song, change the bass in bars 5 to 8 twice and another track once, declare one reference,
and ask for the lineage of the bass in bars 5 to 8: the first version and the two changes are listed with their authors,
the other track's change is not, and the reference is listed. Export with the phrase named: the file beside the song
holds the same record.

**Acceptance Scenarios**:

1. **Given** a phrase that three versions shaped, **When** the musician asks for its lineage, **Then** exactly those three versions are listed, oldest first, each with its author, the kind of change, the reason and how many notes it added and removed in the phrase.
2. **Given** references declared for the song, **When** the lineage is shown, **Then** every declaration is listed with its licence and who declared it, and with none declared the record says "none declared" and does not say that there is no outside material.
3. **Given** an export that names the phrase, **When** the export finishes, **Then** the lineage record of the exported version is one of the exported files, is listed in the manifest with its hash, and is equal to the record the command shows.

---

### User Story 2 - Trust that nothing is missing (Priority: P1)

The musician wants to be sure that the list is whole: every step leads back to the first version, and the notes of the
phrase follow from the steps.

**Why this priority**: It is AC-2.

**Independent Test**: Check a good record: it is accepted. Remove one step, change a step's note count, point a step to a
version that does not exist, or change the stored song: the record is rejected and the step is named.

**Acceptance Scenarios**:

1. **Given** a song changed, undone, restored and merged from a draft, **When** the lineage is shown, **Then** all versions that lead to the song are walked, including both sides of the merge, and the record says how many were walked and that the chain is closed.
2. **Given** a version whose record cannot be read or whose parent is missing, **When** the lineage is asked for, **Then** the record says "open", names the version, and does not claim to be whole.
3. **Given** a record with a step left out or a step altered, **When** it is checked against the song's versions, **Then** it is rejected with the step named.

### Edge Cases

- The phrase has no notes now, but earlier versions had notes there: the steps are listed, and the record says that the phrase is empty now.
- The track did not exist in an early version: that version adds nothing to the phrase and is not listed as a step.
- A step made the same phrase as its parent (it changed something else): it is not listed.
- The phrase's track came from a draft and got another number in the merge: it is followed by its name, so the draft's steps are listed.
- The bars are outside the song, or the track does not exist: a usage error, nothing is written.
- A version made by a model names the role and the model; its prompt text is never part of the record.
- Export without the phrase option: every exported file and the manifest are the same as before this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): For one track and a range of bars the record MUST list every version, on the way from the first version to the shown one, in which the notes of the phrase differ from those of its parent version (for a version with two parents: from both parents), oldest first.
- **FR-002** (AC-1): Each step MUST give the version, its author and kind of author, the role and model when a model made it, the kind of change, the reason, the time, its parents, and the notes added and removed in the phrase (for a merge, against the version it was merged into).
- **FR-003** (AC-1): The record MUST list the references declared for the song in the shown version, or say "none declared" together with the sentence that a declaration is made by a person and is not detected.
- **FR-004** (AC-1): `studio export` MUST, when a phrase is named, write the record of the exported version as one more file and list it in the manifest. Without the option the export MUST stay byte-identical.
- **FR-005** (AC-2): The record MUST say whether its history is closed: every parent that a version names can be read and its content matches its recorded hash, back to a version without a parent. When it is not, the record says "open" and names the version and what is missing.
- **FR-006** (AC-2): The record MUST be checkable against the workspace: a missing, added or altered step, a wrong note count, a wrong reference list or a false "closed" is rejected with the step named. The command and the export check their own record this way before they show or write it; a record that fails is not shown, and the export then writes no file.
- **FR-007** (AC-2): Undone and restored versions and the two sides of a merge MUST stay in the walk; the feature deletes and rewrites no version.
- **FR-008**: The record MUST be available as the studio command `studio song lineage`, read-only, and as an option of `studio export` for the formats MIDI, MusicXML and package.
- **FR-009** (privacy): The record MUST NOT hold prompts, transcripts, keys or file paths of the person's computer.

### Key Entities

- **Phrase**: one track and a range of bars of the shown version.
- **Step**: one version that changed the phrase, with who made it and how.
- **Lineage record**: the phrase, the steps, the declared references, the number of versions walked and whether the history is closed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song with 3 versions that change the phrase and 2 that do not, exactly the 3 are listed (test `backlog.mg_3048.ac01_phrase_lineage`).
- **SC-002**: The exported record is byte-equal to the record the command writes for the same version, and an export without the option is byte-identical to one made before (test `backlog.mg_3048.ac01_lineage_in_export`).
- **SC-003**: 5 of 5 planted false records (step missing, step added, count changed, reference missing, false "closed") are rejected (test `backlog.mg_3048.ac02_false_lineage_refused`).
- **SC-004**: After an undo, a restore and a merge, the number of versions in the workspace is the same before and after the lineage is asked for, and every one that leads to the song is walked (test `backlog.mg_3048.ac02_history_closed`).

## Assumptions

- A phrase is a track and bars in the shown version. Bars are places in time; when a version inserted bars before the phrase, the step that did so is listed as a change of the phrase, which is what the notes in those bars show.
- The declared references are those the person recorded for the song (`studio licence`), which the song keeps. They belong to the whole song, because the declaration names no bars.
- The archive already carries every version, so it needs no extra record.
