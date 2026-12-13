# Feature Specification: Bundle staging, replace consent and repeat-export byte identity

**Feature Branch**: `round8/mg-1037-1041-smf` (group G9; spec folder `specs/1041-mg-1041-bundle-staging-replace-consent-repeat`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1041 (Round 8, handle F11-5, group G9, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F12-AC04 and R8F12-AC05 (round8-master-plan.md
section 6). Predecessors MG-1040 and MG-1025. Shared-file order S17 (`src/export/package.cpp`): this feature, then
MG-1068, then MG-1077. Planning note F11 sections 2.2 and 3.3 and open question 5 (default: the GUI asks, the CLI
refuses without `--replace`).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default.

- Q: Which names are refused as traversal and which are only made safe? → A: A name with a `..` segment (between
  separators or at either end, e.g. `..\..\escape`, `../escape`, `..`) is refused with `bundle.unsafe_name`; other
  separators alone are turned into `_` as today (title `AC/DC` gives `AC_DC`). After cleaning, the final path must be
  a direct child of the parent, checked again before writing.
- Q: Which other callers of the bundle export get the replace choice? → A: Only the CLI `export` command
  (`--replace`) and the Studio export (prompt). The library batch export and the studio album export keep their
  behavior by writing into fresh folders; if their target exists they now get `bundle.exists` and report it.
  Test programs that re-export into the same folder pass replace explicitly.
- Q: What is the token in the staging and previous folder names? → A: The same unique token rule the production MIDI
  export uses (process id, time and a counter), so two exports never share a helper folder; tests never depend on its
  value.
- Q: How does the Studio prompt read? → A: "A bundle named <name> already exists in <folder>. Replace it? The old
  bundle is removed only after the new one is complete." Buttons Replace and Cancel (default Cancel); Cancel writes
  nothing and says so in the status bar.
- Q: Which files are in the identity contract? → A: `byte_identical`: `*.mid`, `*.json` (manifest, composition,
  chord_progression, musical_structure, quality_report, export_report, generation_settings, originality_screen),
  `score.musicxml`; `build_dependent`: `generation_settings.json` fields engineVersion, build, environment.compiler;
  `audio`: `preview.wav` depends on the audio backend and is outside the MIDI identity.

### Session 2026-12-12 (amendment 001)

Autonomous run: each answer is the recommended reversible default.

- Q: After a stop between the two moves of a replace, is the old bundle put back or the finished new copy put in place?
  → A: The old bundle is put back (no result ever told the person that the new one was complete). The unfinished
  export's new copy stays where it is and is named in the message.
- Q: When does that happen, and what if the person gave no replace choice? → A: At the next export to the same target,
  before anything is staged, and before the Studio asks its replace question. Without a replace choice the old bundle is
  put back and the export then refuses with `bundle.exists`; both facts are in the message.
- Q: Which folder counts as a previous bundle of ours, and when is it complete? → A: A real folder (not a link) named
  `<safe name>.previous-<token>` with a token of the exporter's own form:
  three groups of lower-case hexadecimal digits joined by `-`, no group starting with 0, the second group at least 8
  digits long (so a date never fits). It is complete when its `manifest.json` is a
  MidiGenesis bundle manifest and every file it lists is present. A file the person edited or added does not make it
  incomplete: putting it back only renames the folder.
- Q: What happens with several such folders, or with one that is incomplete? → A: Nothing on disk changes, the export is
  refused with `bundle.interrupted`, and the message names every such folder and says how to continue.
- Q: How is a second export at the same moment kept from "recovering" a replace that is still running? → A: Both moves,
  and every decision to put a bundle back, happen while holding one lock per parent folder that the system releases when
  its holder ends. The second export waits up to 30 s (the Studio 2 s), then refuses with `bundle.busy` and changes nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An existing folder is never replaced without consent (Priority: P1)

A user exports a song bundle into a folder where a bundle of the same name already exists. The export must not
replace it unless the user said so; when the user agrees, the old bundle is replaced only after the new one is
complete.

**Why this priority**: R8F12-AC04; today an existing bundle is replaced silently and a user folder named
`<name>.partial` or `<name>.previous` is deleted.

**Independent Test**: Export twice into the same parent; the second export without consent is refused and the first
bundle is untouched; with consent the folder holds the new bundle and no helper folder remains.

**Acceptance Scenarios**:

1. **Given** an existing bundle folder `song`, **When** the bundle is exported again without consent, **Then** the
   result is `bundle.exists` naming the folder, the existing folder's files are unchanged (same hashes), and no
   staging folder remains.
2. **Given** the same, **When** exported with consent (replace), **Then** the folder holds the new bundle, the old
   bundle is gone, and no `song.partial-*` or `song.previous-*` folder remains.
3. **Given** user folders named `song.partial` and `song.previous` next to the target, **When** any export runs,
   **Then** both user folders and their files are untouched.
4. **Given** a replace export that fails after the old bundle was moved aside (simulated failure), **When** it
   returns, **Then** the old bundle is back in place unchanged and the error says so.
5. **Given** the command-line export, **When** the target exists, **Then** it refuses unless `--replace` is given;
   **Given** the Studio export, **When** the target exists, **Then** the user is asked and the export replaces only
   on "Replace".
6. **Given** a replace export whose process is ended between its two moves, **When** the same target is exported again,
   **Then** the old bundle is first put back with every byte unchanged, the message says so, and the replace choice
   applies as for any existing bundle.
7. **Given** a replace export whose process is ended before its first move, **Then** the old bundle is at the target
   unchanged; **Given** one ended after its second move, **Then** the complete new bundle is at the target and the old
   copy beside it is kept and named by the next successful export.
8. **Given** no bundle at the target and several previous bundles of ours, or one that is incomplete, **When** the target
   is exported, **Then** the result is `bundle.interrupted`, no file or folder changes, and the message names them.
9. **Given** a replace export that is still between its two moves, **When** a second process exports to the same target,
   **Then** the second changes nothing (it waits, then gives `bundle.busy`) and the first finishes normally.
10. **Given** a bundle of one revision of a song, **When** another revision is exported over it with a replace choice,
    **Then** every file of the bundle comes from the second revision and no file of the first one is left.

---

### User Story 2 - Unsafe names are made safe and traversal is refused (Priority: P1)

A song title can contain characters a file system refuses, a Windows reserved name, non-ASCII letters, or a path
like `..\..\x`. The bundle must land inside the chosen parent folder under a safe name, never outside it.

**Why this priority**: R8F12-AC04 negative (path traversal refused).

**Independent Test**: Export with names `CON`, `aux.txt`, `Café Ünïcode`, `a:b*c?`, `..\..\escape`, `../escape`
and an empty name; each bundle is inside the parent with the documented safe name, or refused for traversal.

**Acceptance Scenarios**:

1. **Given** the name `CON`, **Then** the folder is `_CON`; **Given** `aux.txt`, **Then** `_aux.txt`.
2. **Given** `Café Ünïcode`, **Then** the folder keeps the letters (UTF-8 name) and the export succeeds.
3. **Given** `a:b*c?`, **Then** the folder is `a_b_c`.
4. **Given** `..\..\escape`, `../escape` or `..`, **Then** the export is refused with `bundle.unsafe_name` and nothing
   is written outside or inside the parent; **Given** `AC/DC`, **Then** the folder is `AC_DC`.
5. **Given** a read-only or missing parent, **Then** the export fails with `bundle.no_parent` or `bundle.io` and
   leaves nothing behind.

---

### User Story 3 - Repeat export is byte-identical (Priority: P2)

Exporting the same project twice with the same options on the same build gives the same bytes for every MIDI file
and every JSON file; anything allowed to differ is declared.

**Why this priority**: R8F12-AC05.

**Independent Test**: Export twice into two folders; compare every file's hash; the bundle manifest lists the
identity contract.

**Acceptance Scenarios**:

1. **Given** the same composition, request and options on one build, **When** exported twice, **Then** every `.mid`,
   `.json` and `.musicxml` file is byte-identical, and `manifest.json` is identical.
2. **Given** the manifest, **When** read, **Then** it states the identity contract: `identity.byte_identical` lists
   the file patterns guaranteed identical on the same build; `identity.build_dependent` names the fields that change
   with the build (`generation_settings.json` engineVersion, build, compiler); `identity.audio` states that
   `preview.wav` depends on the audio backend and is not part of the MIDI identity.
3. **Given** a planted change of one MIDI byte in the second export, **When** the check runs, **Then** it fails and
   names the file.

### Edge Cases

- The staging folder name is unique per export (`<name>.partial-<token>`), so two exports never share it.
- A crash can leave a `<name>.partial-<token>` folder (the copy being written) and, during a replace, a
  `<name>.previous-<token>` folder (the old bundle). A later export never deletes either; it only puts the old bundle
  back under its own name (FR-009). A `.partial-` folder is never taken for a bundle, even when its files are complete.
- A first export (no old bundle) that is stopped leaves at most a `.partial-` folder; the next export works normally.
- A folder the person made, such as `song.previous`, `song.previous-mine` or `song.previous-2026-12-12`, is not of the
  exporter's form: it is never moved, read as a bundle or a reason to refuse.
- A person who deletes a bundle by hand while a complete `.previous-` folder from an earlier stop is still there gets that
  older bundle put back, and is told, at the next export to that name.
- A target that exists as a file (not a folder) is refused with `bundle.exists`.
- A folder with the bundle's name that is not a bundle (the person's own files, another program's `manifest.json`, a damaged
  `manifest.json`) is refused with `bundle.exists` even with a replace choice, and is not touched (FR-015). An empty folder
  may be replaced, with the replace choice.
- Replacing a bundle whose folder is open in another program may fail to move; the old bundle stays, the error says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bundle export MUST stage into a new uniquely named folder `<safe name>.partial-<token>` and MUST NOT
  delete any folder it did not create in the same call.
- **FR-002**: An existing target MUST be refused with `bundle.exists` unless the caller passes an explicit replace
  choice.
- **FR-003**: With replace, the old target MUST move to `<safe name>.previous-<token>` only after the new bundle is
  complete, the new bundle MUST move into place, and the old one MUST be removed only after that succeeds; on failure
  the old bundle MUST be restored.
- **FR-004**: The command-line bundle export MUST accept `--replace`; without it an existing target is refused. The
  Studio export MUST ask before replacing.
- **FR-005**: Names MUST be made safe (invalid characters and separators to `_`, reserved Windows names prefixed with
  `_`, Unicode letters kept); a name with a `..` segment MUST be refused with `bundle.unsafe_name`, and the final
  path MUST be a direct child of the parent (Clarifications). A parent written with a trailing separator (`out/`) is the same
  folder as without it.
- **FR-006**: Repeat export on one build MUST be byte-identical for every MIDI, JSON and MusicXML file, and
  `manifest.json` MUST declare the identity contract of User Story 3 scenario 2.
- **FR-007**: Each fault case (collision, reserved name, Unicode, invalid characters, traversal, missing or
  read-only parent, failure after the swap began) MUST have a test with the expected outcome typed by hand.
- **FR-008**: Error codes MUST be: `bundle.exists` (target exists, folder or file, without replace),
  `bundle.unsafe_name` (`..` segment), `bundle.no_parent` (parent missing), `bundle.io` (staging or file write failed;
  staging of this call removed), `bundle.swap` (moving the old or new bundle failed; message says whether the previous
  bundle was restored), `bundle.interrupted` (leftovers of an interrupted replace need the person's choice, FR-010) and
  `bundle.busy` (another export holds the replace, FR-011).
- **FR-009**: When the target is missing and exactly one previous bundle of ours exists and is complete, the next export to
  that target MUST put it back by renaming it, before staging anything, and MUST say so in its result and in every error
  of that export. The sentence is "a copy of '<name>' left by an earlier export was put back"; when the same export then
  replaced it, "... was put back and then replaced".
- **FR-010**: When several previous folders of ours exist, or the only one is incomplete, and the target is missing, the
  export MUST change nothing, MUST return `bundle.interrupted` and MUST name every such folder in the message.
- **FR-011**: Both moves of a replace and every decision of FR-009 and FR-010 MUST happen under one lock per parent folder,
  released by the system when its holder ends. A second export that cannot get it within 30 s (the Studio: 2 s) MUST return
  `bundle.busy` and change nothing. Where the lock cannot reach (another computer or another user on a shared folder),
  the moves themselves MUST still never mix two bundles or lose one.
- **FR-012**: Every file of a bundle MUST come from the one revision handed to the export.
- **FR-013**: The Studio MUST look for an interrupted replace before it asks its replace question, and the question MUST
  say when the previous bundle was put back. Cancel then writes nothing more and leaves that bundle in place, and the
  message says that the folder was renamed back. For `bundle.interrupted` the Studio's message itself names the folders.
  The Studio waits for another export at most 2 s per wait.
- **FR-014**: When the replaced bundle cannot be fully removed, the export MUST succeed and say "could not be fully removed"
  with the folder that holds what is left.
- **FR-015**: A replace choice MUST apply only to a folder whose `manifest.json` has the schema `midigenesis.bundle`, or to an
  empty folder. Any other existing file or folder MUST be refused with `bundle.exists` and left untouched, checked before
  staging and again right before the first move. No other property of the bundle is checked, so an edited or incomplete
  bundle can be replaced. The Studio MUST NOT call anything else a bundle and MUST NOT ask to replace it.
  Its question about a bundle MUST say that everything in the folder is removed, the person's own files included.
- **FR-016**: Right before the old folder is deleted, the moved folder MUST be checked once more. Unless it is still a bundle,
  or still empty when it was empty, it MUST be kept unchanged and the result MUST name it.
- **FR-017**: `studio export --format package` MUST refuse a folder that is not a bundle in a dry run as in a real run, and
  MUST NOT advise `--overwrite` for it.

### Key Entities

- **Replace choice**: refuse (default) or replace.
- **Previous bundle of ours**: `<safe name>.previous-<token>`, complete or incomplete (Clarifications 2026-12-12).
- **Identity contract**: byte-identical patterns, build-dependent fields, audio note.

## Success Criteria *(mandatory)*

- **SC-001**: 0 existing folders changed or removed without a replace choice, in every fault case.
- **SC-002**: 0 folders outside the chosen parent written in every name case.
- **SC-003**: 100% of MIDI, JSON and MusicXML files identical across two exports on one build.
- **SC-004**: Every fault case has a hand-typed expected outcome that the test confirms.
- **SC-005**: After a process is ended at each of the three points of a replace, the next export finds 100% of the files of
  either the old bundle or the new one at the target, byte for byte, and never files of both.
- **SC-006**: 0 folders deleted or renamed in every ambiguous case, and 0 bundles put back while another export holds the
  replace.
- **SC-007**: 0 files deleted from a folder that is neither a bundle nor empty, with every combination of replace choice and caller.

## Assumptions

- Behavior change (planning note 3.3): a bundle export into an existing folder no longer replaces silently; this is
  an intentional defect fix (AC04), reported to the lead for PM awareness.
- The production MIDI folder already refuses an existing destination and uses a unique staging name; it is unchanged.
- The Studio prompt is the smallest change in the export action; richer recovery wording is MG-1077 (S17 order).
- Process ends have tests (written and compiled, not run yet: run deferred to the final test run); a power cut is not
  simulated. It is covered as far as the file system keeps the order of folder
  renames.
- The loss report asked for by amendment 001 was delivered by MG-648 and is cited, not rebuilt, here.
- `preview.wav` variation is outside the MIDI identity contract (AC05 negative).
