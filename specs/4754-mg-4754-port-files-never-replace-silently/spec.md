# Feature Specification: An export split by port never replaces a file without saying so

**Feature Branch**: `feat/mg-4754-4755-no-overwrite` (ledger id MG-4754, spec folder `specs/4754-mg-4754-port-files-never-replace-silently`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4754, a lost-work fault confirmed by the lead in main's code.

## Background (facts at integ/rolling 9c3edf840f)

- A MIDI export that uses more than one port writes one file per port: `song.mid` becomes `song-port1.mid`, `song-port2.mid` and
  so on. The chosen name itself is then not written.
- The command line compares only the chosen name with the input, so `export song-port1.mid --out song.mid --ports 2` replaces its
  own input and exits 0.
- The studio's save dialog asks only about the chosen name. An existing `song-port2.mid` is replaced without a question.
- The files are written one after the other. If the second cannot be written, the first is already new and the message names only
  the file that failed.
- A command-line export to one file replaces an existing file without asking. `docs/cli/README.md` and scripts rely on that.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Does the command line refuse an existing older port file that is not an input? → A: No. It is replaced, as a single-file export does with an existing `--out`, because repeating a split export in a script must keep working. But the person never typed the port names, so each replaced one is named on standard error; nothing is lost silently.
- Q: Does the studio ask again about the one name the save dialog already asked about? → A: No. The question covers only names the dialog could not know, that is the port names of a split export.
- Q: What happens to files already replaced when a later one cannot be written? → A: They are put back. Only when putting back fails does the message list what is new and what is as before.
- Q: What does the studio show after a failed export? → A: The sentence that states what every file holds now. The general sentence "Nothing was changed" is not used, because it can be false.
- Q: Is a missing routing file, which the export would create, one of the files to compare? → A: Yes, by name, because it would otherwise be written and then replaced by a port file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song being exported is never replaced by its own port files (Priority: P1)

A person exports `song-port1.mid` on the command line with `--out song.mid --ports 2`. One of the names that would be written is
the song being read. The command refuses before it writes anything and names the file.

**Why this priority**: today the person's source is lost and the command reports success.

**Independent Test**: run that export; it exits 2, the input is byte for byte the same and no other file appears.

**Acceptance Scenarios**:

1. **Given** a song `song-port1.mid` that needs two ports, **When** it is exported with `--out song.mid --ports 2`, **Then** the
   command exits 2, names `song-port1.mid` and the input, the input is unchanged and `song-port2.mid` does not exist.
2. **Given** the same song and a routing file whose name is one of the port names, **When** it is exported, **Then** the command
   exits 2 and nothing is written, whether or not the routing file exists yet.
3. **Given** the input is named with other letter case, a relative path or a hard link, **When** a port file would be the same
   file, **Then** the command refuses in the same way.

---

### User Story 2 - The studio asks once about every file it would replace (Priority: P1)

A person exports with "Split across files" to `X.mid`, and `X-port2.mid` already exists. The studio shows one question that lists
every existing file that would be replaced. "No" writes nothing.

**Why this priority**: the save dialog's own question covers only the chosen name, so an unrelated file is lost unseen.

**Independent Test**: place an `X-port2.mid`, export split to `X.mid` and answer "no"; the old file is unchanged and no port file
exists.

**Acceptance Scenarios**:

1. **Given** `X-port2.mid` and `X-port3.mid` exist, **When** the split export to `X.mid` runs, **Then** exactly one question appears
   and it names both files and not `X-port1.mid`.
2. **Given** that question, **When** the person answers "no" or closes it, **Then** no file is written or changed and the status bar
   says that nothing was written.
3. **Given** that question, **When** the person answers "yes", **Then** all port files are written.
4. **Given** none of the port files exists, **When** the export runs, **Then** no question appears.
5. **Given** the song fits one file, **When** it is exported to a name the save dialog has already asked about, **Then** no second
   question appears.

---

### User Story 3 - A set of port files is written whole, or the person is told what is new (Priority: P2)

If one of the files cannot be written, the files already replaced are put back. The message says that no file was changed, or names
every file that is new and every file that is as before.

**Why this priority**: port files belong together; one new file beside an old one is a broken song that looks whole.

**Independent Test**: make the second port name impossible to write; the export fails, the first name holds what it held before
and the message says so.

**Acceptance Scenarios**:

1. **Given** `song-port2.mid` is a folder and `song-port1.mid` is an older file, **When** the song is exported to two ports, **Then**
   the export fails, `song-port1.mid` is unchanged and the message says that no file was changed.
2. **Given** a routing file would be written in the same export, **When** a port file cannot be written, **Then** the routing file
   is not left behind.
3. **Given** a file cannot be put back, **When** the export fails, **Then** the message names the files that are new, the files that
   are as before and where the earlier content is kept.

4. **Given** the studio, **When** a port file cannot be written, **Then** the status bar shows the file that failed and the state of the
   files, not a general sentence.

### Edge Cases

- The song needs only one port: the names and the behaviour stay as today, including the existing refusal of `--out` naming the input.
- An older port file that is not a file of this command: the command line replaces it, as a single-file export does, and names it
  as replaced. Repeating an export stays possible in scripts.
- A port file of an earlier export with more ports (`song-port3.mid` when two are written) is not touched.
- The program is killed while files are being replaced: every name holds either its old or its new content, never a part of one.
- Two names in one export mean the same file: refused, nothing is written.
- A port file that another program makes between the question and the write is replaced without being named.
- A killed program can leave working files `.mg-NUMBER-N.new` and `.mg-NUMBER-N.old`; the `.old` file is the earlier content.
- The disk does not confirm the last step: every file is in place, the replaced files are named and the exit code is 3.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before its first write, an export MUST compare every file name it will write, the port names it makes itself included, with
  the song it reads and with every other file named in the command. An input that is itself called `X-port1.mid` is such a case. If two mean the same file it MUST exit 2, name both and write nothing.
- **FR-002**: "The same file" MUST include another letter case where the disk ignores case, a relative path, a short name, a hard
  link and a symbolic link, wherever the system can tell.
- **FR-003**: On the command line, any other existing file MUST be replaced as in a single-file export. When the export is split by
  port, each replaced file MUST be named on standard error as replaced.
- **FR-004**: In the studio, a split export that would replace existing files MUST ask one question that lists all of them, with
  "no" as the default. Any answer but "yes" MUST write nothing and say so.
- **FR-005**: The files of one export MUST be written as a set: when one cannot be written, the files already replaced are put back
  and new ones are removed. The message MUST name the file that failed and say that no file was changed, or name each file that is new
  and each that is as before.
- **FR-006**: The bytes of every written file, the file names and the standard output of a successful export MUST stay as they are.
- **FR-007**: After a failed export the studio MUST show the message of FR-005 itself. It MUST NOT show a general sentence that says
  nothing was changed. If all files are in place and only the confirmation of the disk failed, it MUST say that the files are written.

### Key Entities

- **Planned file**: a name and the content an export will write to it; known before the first write.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every case of User Story 1 the input is byte for byte unchanged and the exit code is 2.
- **SC-002**: In the studio, one question lists 100% of the existing files that would be replaced; "no" changes no file.
- **SC-003**: With a write failure at any file of the set, no file differs from before, or the message names each one that does.
- **SC-004**: The existing export tests pass unchanged, and a repeated split export on the command line still exits 0.
- **SC-005**: With today's behaviour put back, the tests of User Stories 1, 2 and 3 each fail.

## Assumptions

- The studio does not know the file an imported song came from; the question of FR-004 covers that file like any other.
- Bundle exports (`export --dir`, the studio's bundle) are left out: they write a whole folder and never replace one without a yes (MG-1041);
  the song inside that folder is MG-4755, the person's other files in it are MG-4876.
- MCP's export returns bytes and writes no file, so it is not affected.
- Part-clip exports (group 18) and the failed import that deletes files (MG-4747) are separate work.
- No network, provider or privacy behaviour is touched.
- New sentences that a person sees are listed for the owner in the plan.
