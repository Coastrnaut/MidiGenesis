# Feature Specification: Bundle staging, replace consent and repeat-export byte identity

**Feature Branch**: `round8/mg-1037-1041-smf` (group G9; spec folder `specs/1041-mg-1041-bundle-staging-replace-consent-repeat`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1041 (Round 8, handle F11-5, group G9, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F12-AC04 and R8F12-AC05 (round8-master-plan.md
section 6). Predecessors MG-1040 and MG-1025. Shared-file order S17 (`src/export/package.cpp`): this feature, then
MG-1068, then MG-1077. Planning note F11 sections 2.2 and 3.3 and open question 5 (default: the GUI asks, the CLI
refuses without `--replace`).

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
4. **Given** a name containing a path separator or `..` segments that would leave the parent, **Then** the export is
   refused with `bundle.unsafe_name` and nothing is written outside or inside the parent.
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
- A crash leaves only `<name>.partial-<token>` folders that MidiGenesis created; they are never deleted by a later
  export (only by the export that created them).
- A target that exists as a file (not a folder) is refused with `bundle.exists`.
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
- **FR-005**: Names MUST be made safe (invalid characters to `_`, reserved Windows names prefixed with `_`, Unicode
  letters kept); a name that would resolve outside the parent MUST be refused with `bundle.unsafe_name`.
- **FR-006**: Repeat export on one build MUST be byte-identical for every MIDI, JSON and MusicXML file, and
  `manifest.json` MUST declare the identity contract of User Story 3 scenario 2.
- **FR-007**: Each fault case (collision, reserved name, Unicode, invalid characters, traversal, missing or
  read-only parent, failure after the swap began) MUST have a test with the expected outcome typed by hand.

### Key Entities

- **Replace choice**: refuse (default) or replace.
- **Identity contract**: byte-identical patterns, build-dependent fields, audio note.

## Success Criteria *(mandatory)*

- **SC-001**: 0 existing folders changed or removed without a replace choice, in every fault case.
- **SC-002**: 0 folders outside the chosen parent written in every name case.
- **SC-003**: 100% of MIDI, JSON and MusicXML files identical across two exports on one build.
- **SC-004**: Every fault case has a hand-typed expected outcome that the test confirms.

## Assumptions

- Behavior change (planning note 3.3): a bundle export into an existing folder no longer replaces silently; this is
  an intentional defect fix (AC04), reported to the lead for PM awareness.
- The production MIDI folder already refuses an existing destination and uses a unique staging name; it is unchanged.
- The Studio prompt is the smallest change in the export action; richer recovery wording is MG-1077 (S17 order).
- `preview.wav` variation is outside the MIDI identity contract (AC05 negative).
