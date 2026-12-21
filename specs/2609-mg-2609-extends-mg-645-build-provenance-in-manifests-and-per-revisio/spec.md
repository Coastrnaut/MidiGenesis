# Feature Specification: Which build made this, and where does a replay first differ

**Feature Branch**: `feat/g-build-prov`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2609, an addition to the passed MG-645 (owner decision 323 starts it). MG-645 records compiler, floating-point
mode, build type and engine version per version. Missing: the source commit, the exact Qt and Python versions, one command
that replays the history and names the first difference, the settings a song was made with, and the build on audit and run
records.

## Clarifications

### Session 2026-12-21

Answered with documented defaults (no blocking questions, project rule).

- Q: Does the history command stop at the first difference? → A: No. It reports every version and names the first difference.
- Q: Is a difference an error of the command? → A: No. It succeeds and the outcome says `differs`, as `studio reproduce` does.
- Q: Which part of the history is walked? → A: The chosen branch (default main) through the first parent of each version, the
  one it was saved on top of. Merged-in versions are on their own branch.
- Q: Where is the build of an audit record shown? → A: In the workspace program's check of the audit records, by counts per
  build and the count of records without one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the first version that no longer replays (Priority: P1)

A person has a song with several versions and a newer program. One command goes through the versions from the first to the
last, makes each planned version again from its kept inputs, and names the first version, part and event that differ.

**Why this priority**: a version number alone cannot tell where two results part.

**Independent Test**: a song with three planned versions, one stored with a changed note; the command names it.

**Acceptance Scenarios**:

1. **Given** a song whose planned versions all replay, **When** the command runs, **Then** each is reported as reproduced,
   with the hash of the music that was made again, and no first difference is named.
2. **Given** a version whose stored music differs from its replay in one note, **When** the command runs, **Then** the
   first difference names that version, the part and the first event with its tick on both sides.
3. **Given** a version edited by hand, **When** the command runs, **Then** it is listed as kept but not replayable, with
   the reason, and is not counted as reproduced.
4. **Given** a song that was closed and opened again, **When** the command runs, **Then** each version shows its author,
   the model that wrote it (or that none is recorded) and the build that saved it.
5. **Given** any result of the command, **When** it is read, **Then** it lists what the replay does not establish (FR-007).

---

### User Story 2 - Compare the tools of two builds (Priority: P1)

**Why this priority**: "Qt: yes" does not explain a difference; the exact versions do.

**Independent Test**: read a manifest of this build; compare a version saved by this build with one saved by another.

**Acceptance Scenarios**:

1. **Given** an export or an experiment run, **When** its manifest is read, **Then** it names the exact compiler, Qt,
   Python and build-tool versions and the source commit.
2. **Given** a value that the build does not know, **When** it is shown, **Then** it reads "unknown" and its name is in the
   list of missing values; a tool the build does not use reads "not_used" and is not missing.
3. **Given** a song saved by two builds, **When** the history command runs, **Then** both builds are listed separately
   with their complete values, the values that differ and the values that are missing.
4. **Given** the values of a build, **When** they are searched, **Then** they hold no path, user name or credential (FR-012).

---

### User Story 3 - An export keeps how the song was made (Priority: P2)

**Why this priority**: the seed and settings are lost to a reader who has only the exported folder.

**Independent Test**: export a song compiled from a plan with a known seed; read its settings; change a file; replay.

**Acceptance Scenarios**:

1. **Given** a song compiled from a plan, **When** it is exported, **Then** the settings file holds the seed, the
   compile settings and the plan's hash as they were at creation, and the model that served it, or says that none is recorded.
2. **Given** an exported folder in which a listed file was changed, **When** it is replayed, **Then** the replay is refused
   and the file is named.
3. **Given** an unchanged folder, **When** it is replayed, **Then** the regenerated music is compared by hash as before.

---

### User Story 4 - Audit records name their build (Priority: P2)

**Why this priority**: a recorded exchange cannot be tied to the program that made it.

**Independent Test**: record a planned exchange with a stand-in model and read the record's build.

**Acceptance Scenarios**:

1. **Given** a recorded exchange, **When** the record is read, **Then** the build and source commit that wrote it are known.
2. **Given** a record from before this feature, **When** it is read, **Then** its build is "unknown" and the audit check gives the same result.

### Edge Cases

- A version from before this feature: source commit and tools read "unknown"; nothing is guessed from the running program.
- A version whose plan no longer compiles: reported as failed with the first message; it is the first difference.
- More versions than the limit (10 000): refused with the number, not cut silently.
- Damaged build data in a version record: reported as damage by the history check, never shown as a build.
- The commit ends in "-dirty": shown as it is; the report says that such a commit does not identify the source.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each new version MUST keep the source commit and the versions of Qt, Python, the build tool and the platform
  kit of the build that saved it, beside the four values of MG-645. Older versions MUST read "unknown".
- **FR-002**: A read-only command MUST walk the versions of a branch from the first to its head (through first parents), replay
  each version that has an attached plan with the settings stored in it, and compare the music byte by byte.
- **FR-003**: Each version MUST have one state and the hash of its kept music: `reproduced` (the replay is equal byte by
  byte), `differs` (it is not), `failed` (the kept plan gives no music any more, with the first message), or
  `not_replayable` with a reason: `initial` (the empty first version), `edited` (changed after its plan) or `no_plan`.
- **FR-004**: The first version that is `differs` or `failed` MUST be named with its number, and for `differs` the first
  differing part and the first differing event (tick and content on both sides). When one side has ended, its event is null.
- **FR-005**: For each version the command MUST show author, kind of author, operation, model (or null) and build.
- **FR-006**: The command MUST list the distinct builds with all values, the names of missing values, and the names of the
  values that differ from the running build.
- **FR-007**: The command's result MUST list what it does not establish: replay of songs outside this history, transfer to
  another machine, comparison of two songs, and the source of a "-dirty" commit.
- **FR-008**: Export settings and experiment run records MUST hold the toolchain of the running build, with
  missing values named. `--version --json` MUST stay unchanged.
- **FR-009**: Export settings MUST hold how the song was made: seed, compile settings, plan hash and served model as
  recorded in the song, each null when not recorded.
- **FR-010**: Replaying from an exported folder MUST first check the hashes of the files its list names, and MUST refuse a
  missing or changed file by name. A settings file without a list beside it works as before.
- **FR-011**: Each new audit record MUST have the build that wrote it, stored in the same step; earlier records read
  "unknown" and the audit chain MUST stay valid. The check of the audit
  records MUST count the records per build and those without one.
- **FR-012**: Nothing recorded may contain a path, user name or credential.

### Key Entities

- **Toolchain**: compiler, floating-point mode, build type, engine version, source commit, Qt, Python, build tool
  (CMake), platform kit (the development kit of the operating system).
- **Version build**: the toolchain stored with a version or an audit record.
- **History replay**: the ordered states of the versions and the first difference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In planted histories the first difference is named correctly in 100% of the cases (version, part, tick).
- **SC-002**: 100% of new versions and audit records name the build that wrote them, also after closing and reopening.
- **SC-003**: 0 missing values are shown without being listed as missing.
- **SC-004**: A changed or missing listed file is refused in 100% of planted cases.
- **SC-005**: Existing songs, archives and their hashes read as before.

## Assumptions

- Python is not part of the product. The value is the Python that the build found for the experiment scripts, else "unknown".
- The versions are taken when the build is configured, as the source commit is.
- A program from before this feature reports the added build data of a version as unknown content in its history check, as
  after earlier additions of this kind; reading music with older programs is not promised.
- The comparison of replay and stored music uses the export form that `studio reproduce` uses.
- The build of an audit record is not protected by the audit chain: the chain covers a fixed set of fields. A person who can
  change the song's files could change it unnoticed.
- Storage layout versions do not change; other work may be adding one at the same time.
