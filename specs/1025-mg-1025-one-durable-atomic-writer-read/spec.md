# Feature Specification: One durable atomic writer, one reader and shared path helpers

**Feature Branch**: `round8/mg-1023-1027-errors-helpers` (group G6; spec folder
`specs/1025-mg-1025-one-durable-atomic-writer-read`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1025 (Round 8, handle F08-3, group G6, wave 1b). Plan entry "MG-1025 — F08-3" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F08-AC02 (atomic write) in `round8-master-plan.md`
§6; decision row B03. Planning note `F08-shared-utilities.md` on `round8/plan-f07-f08` (§2.2 AC02, §2.3 File I/O and
Paths, §3.3, §6 AC02, §9 Q2), folded in here. Predecessors: MG-1023 (error registry) and MG-1018 (G5 canonical
resources, so path defaults move first and the path helpers are not moved twice). Specify..analyze run now;
implementation starts only after the lead reports MG-1018 done. Shared file order S12 (src/midi/smf.cpp,
src/platform/** I/O, src/core/project.cpp): MG-1025 is the first writer.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Does the containment check resolve symbolic links and existing path parts, or compare text only? → A: It
  resolves like the two identical studio variants do today (weakly canonical form of both paths: existing parts are
  resolved, including links, the rest normalized), then compares whole components under the case rule. A link inside
  the folder that points outside is therefore "outside".
- Q: What is the temporary file's name, and are leftover temporary files cleaned up automatically? → A:
  `.<target name>.<process id>-<counter>.tmp` in the target's folder. Leftovers from a killed process are never
  deleted automatically (the tool never deletes files it did not create in this run); they are harmless and named so
  a person can recognise them.
- Q: How is the test fault switch reached, and can a normal run trigger it? → A: Only through an explicit option
  passed by the caller (a test); there is no environment variable or file that turns it on, so normal runs cannot
  trigger it.
- Q: What does the save report if the replace succeeded but the folder flush on POSIX failed? → A: `io.rename` with a
  message saying the new content is in place but may not be durable; this is the one failure after which the target
  holds the new content, and it is documented as such.
- Q: When two saves to one target race, which content wins? → A: The one whose replace happens last; each replace is
  whole, so the target is always one complete content.

### Session 2026-12-20

Residual from the full review (RR15-0004, CX012-0161, ledger acceptance): the legacy MIDI export and replay digest
comparison, event order, bounds and path checks were not covered by a named test. Lead-brief default (reversible): one
added case, no product change.

- Q: What is the "legacy" MIDI export the new writer is compared with? → A: the pre-MG-1025 save, which wrote the
  serialized bytes with a plain binary stream; the test keeps a frozen copy of that write and a hand-typed byte list
  of a small fixed song, and compares the SHA-256 of both files with a hand-recorded value.
- Q: What does "replay" mean here? → A: reading the saved file back through the MIDI byte reader and the SMF parser,
  then serializing it again: the events keep their order and the digest is unchanged.

## User Scenarios & Testing *(mandatory)*

The users are people saving songs and projects (a save must never leave a half-written or empty file), the tools that
write records, and developers who need one place to read and write files safely.

### User Story 1 - A failed save never damages the previous file (Priority: P1)

A person saves a project or exports a MIDI file while the disk fills up, the target is locked by another program, or
the process is killed. The previous version of the file must stay intact and readable, and no partial file may be
left in its place. Today two copies of the save routine write a fixed `<name>.tmp` beside the target and rename it,
without forcing the data to the disk first; two saves to the same target at once use the same temporary name.

**Why this priority**: R8F08-AC02; losing a saved song is the worst failure a composition tool can have.

**Independent Test**: with a test fault switch, make each step of a save fail in turn and compare the target's
SHA-256 with the hand-recorded value of the old content; list the folder for leftover temporary files.

**Acceptance Scenarios**:

1. **Given** an existing file with known content, **When** a save fails at creating the temporary file, at writing (disk
   full), at flushing to the device, at making the backup or at replacing the target (permission denied or locked),
   **Then** the save reports a typed error with the step's existing code (`io.open`, `io.write`, `io.write`,
   `io.backup`, `io.rename`), the target's SHA-256 equals the recorded old value, and no temporary file of that save
   remains.
2. **Given** a successful save, **When** the target is read back, **Then** its bytes equal the saved bytes exactly and
   no temporary file remains.
3. **Given** a save asked to keep a backup and an existing target, **When** it succeeds, **Then** `<target>.bak` holds
   the old content and the target holds the new content.
4. **Given** a child process killed after it flushed the temporary file and before it replaced the target, **When** the
   parent inspects the folder, **Then** the target still has the old content, and a following save to the same target
   succeeds.
5. **Given** two saves of different content to the same target running at the same time, **When** both finish, **Then**
   the target holds exactly one of the two contents (never a mix), and no temporary file remains.

---

### User Story 2 - One reader with a size limit and a typed error (Priority: P1)

A developer reading a file needs one routine that refuses a file over a size limit, tells a missing file from an
unreadable one, and never returns an empty string to mean "failed". Today two readers implement the same steps with
different messages, and a third returns an empty string on any failure.

**Why this priority**: an empty result taken for an empty file hides errors (R8F08-AC03's negative case relies on the
same rule).

**Independent Test**: read a missing path, a folder, a file over the limit, an empty file and a normal file; compare
each result with the expected value or error code.

**Acceptance Scenarios**:

1. **Given** a missing path, **When** read, **Then** the error is `io.not_found` and names the path.
2. **Given** a file larger than the limit, **When** read, **Then** the error is `io.too_large` and no content is
   returned.
3. **Given** a folder path, **When** read as a file, **Then** a typed error is returned (`io.not_found` as today for the
   core reader), never an empty success.
4. **Given** an empty file, **When** read, **Then** the result is a successful empty content.
5. **Given** the existing core and MIDI readers, **When** they forward to the one reader, **Then** each keeps its current
   codes and messages.

---

### User Story 3 - One containment check and path spellings (Priority: P2)

A developer checking that an output path stays inside an allowed folder needs one check with a stated case rule, so a
path such as `C:/a/bc/x` is never taken as inside `C:/a/b`, and `..` cannot climb out. Today seven variants exist with
different case and normalization rules.

**Why this priority**: containment checks guard exports and workspace folders against writing outside them.

**Independent Test**: a table of (target, folder, case rule) with the expected answer.

**Acceptance Scenarios**:

1. **Given** folder `C:/a/b` and target `C:/a/bc/x`, **When** checked, **Then** the answer is "outside".
2. **Given** folder `C:/a/b` and target `C:/a/b/../c`, **When** checked, **Then** the answer is "outside".
3. **Given** folder `C:/a/b` and target `C:/A/B/x`, **When** checked with the case-insensitive rule, **Then** "inside";
   with the exact rule, "outside".
4. **Given** the folder itself as target, **When** checked, **Then** "inside" (the strict proper-ancestor variant of the
   corpus reader is kept separately).
5. **Given** a path, **When** spelled for output, **Then** the generic form uses `/` on every platform and the native
   form uses the platform separator; both are UTF-8.

---

### User Story 4 - One repository-root finder for tools (Priority: P3)

A tool started inside the checkout needs to find the repository root by a stated marker file, walking up from a start
folder, and must say clearly when no root is found.

**Why this priority**: three tools use three rules; only the repository checker's rule is moved in this feature.

**Independent Test**: a temporary folder tree with the marker at a known level.

**Acceptance Scenarios**:

1. **Given** a tree `root/CMakePresets.json` and start `root/a/b`, **When** searching for `CMakePresets.json`, **Then**
   the result is `root`.
2. **Given** no marker up to the file-system root, **When** searching, **Then** a typed error `io.not_found` is returned.

### Edge Cases

- The temporary file is created in the target's own folder (same volume), so the replace is atomic; its name is
  unique per save (`.<target name>.<process id>-<counter>.tmp`), so concurrent saves do not share it; leftovers of a
  killed process are not deleted automatically.
- A leftover temporary file from a killed save is never read as the target and does not block the next save.
- A target that is a folder, or a target whose folder does not exist, fails at creating the temporary file
  (`io.open`) and leaves nothing behind.
- A read-only target fails at the replace step (`io.rename`) and the old file stays.
- The backup copy failing leaves the target untouched (as today, `io.backup`).
- Zero-byte content is a valid save.
- Paths with non-ASCII characters (UTF-8) work for save, read and containment.
- Error messages name the path; they never include file content.
- Tools that are not edited here: `tools/evidence` (RC1 binary; shared order S9 has no MG-1025 step), `tools/ledger`
  (shared order S2) and tests; their copies move in later features after the paid window.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: There MUST be one atomic-save routine for bytes and for text, usable without the core library, that
  writes a uniquely named temporary file in the target's folder, flushes it to the storage device, then replaces the
  target in one step; with the backup option it first copies the old target to `<target>.bak` (an existing `.bak` is
  overwritten; no backup is made when the target does not exist yet). "Flushed to the storage device" means the
  operating system's write-back to the device has completed for that file (Windows: file buffers flushed; POSIX:
  file synchronised).
- **FR-002**: On a failure at any step up to and including the replace, the routine MUST leave the old target byte-identical, MUST remove its temporary
  file, and MUST return a typed error with the existing code of that step (`io.open`, `io.write`, `io.backup`,
  `io.rename`); it never throws.
- **FR-003**: After a successful replace the routine MUST make the replace durable (folder flush on POSIX; write-through
  replace on Windows). If the POSIX folder flush fails, it returns `io.rename` stating that the new content is in
  place but may not be durable (the only failure that leaves the new content).
- **FR-004**: The routine MUST offer a test-only fault switch, reachable only through an explicit caller option (no
  environment variable or file), that makes a named step fail (create, write, flush, backup, replace) or pause before
  the replace, without changing behaviour when unused.
- **FR-005**: The existing core text save and MIDI byte save MUST forward to the one routine and keep their exact error
  codes and messages; the content they write MUST be byte-identical to today.
- **FR-006**: There MUST be one size-capped file reader returning content or a typed error (`io.not_found`,
  `io.too_large`, `io.open`, `io.read`), never an empty string for failure; the existing core and MIDI readers forward
  to it and keep their codes and messages.
- **FR-007**: There MUST be a generic UTF-8 path spelling (`/` separators) beside the existing native one, and one
  containment check taking an explicit case rule (exact or case-insensitive) that resolves both paths to their weakly
  canonical form (existing parts resolved, including links; `.` and `..` normalized) and compares whole path
  components.
- **FR-008**: There MUST be one repository-root finder taking a start folder and a marker file name, returning the
  folder or `io.not_found`.
- **FR-009**: Product callers in `src/` whose current semantics are identical MUST be moved to the shared routines, and
  the repository checker's root finder moves when its rule (marker `CMakePresets.json`, walk up from the absolute
  normalized start) is identical (the list is in the plan); callers with different semantics (for example the empty-string reader in the platform layer,
  the case-insensitive workspace CLI check, the corpus proper-ancestor check) are kept and listed with the reason.
- **FR-010**: The new error codes needed beyond MG-1023's registry (`io.open`, `io.backup`) MUST be appended to it.
- **FR-011**: The only intended behaviour differences are the temporary file name and the added device flush; no
  content written, project or MIDI bytes, fixture hash, error code or message may change.
- **FR-012**: Nothing in `tools/evidence`, `tools/ledger`, tests' local helpers or RC1 paths is edited by this feature.
- **FR-013**: A named test (`core.util_midi_export_digest`) MUST show that a small fixed song saved through the MIDI
  byte save gives the same bytes and SHA-256 as the legacy plain-stream write and as a hand-typed byte list; that
  reading it back (byte reader, SMF parser) keeps every event in order and serializes to the same digest; that the
  reader's size limit and the parser's event limit refuse it with their typed codes (`io.too_large`,
  `midi.too_many_events`) and no content; and that the export path is inside its folder while a `..` path is not.

### Key Entities

- **Save request**: target path, content (bytes or text), backup flag, optional fault switch.
- **Save step**: create, write, flush, backup, replace, durable (each with its error code).
- **Read request**: path, size limit.
- **Case rule**: exact or case-insensitive component comparison.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 5 failing steps, 100% of runs leave the old target's SHA-256 equal to the recorded value
  and 0 temporary files of that save.
- **SC-002**: The killed-child case and the 2-writer concurrency case (at least 20 rounds) leave the target equal to a
  complete old or new content in 100% of rounds.
- **SC-003**: All 5 reader cases and all containment-table cases (at least 10 rows) give the expected result.
- **SC-004**: 0 changes to saved project and MIDI bytes and fixture hashes: the existing project, MIDI export and
  golden tests pass with no expectation edit.
- **SC-006**: `core.util_midi_export_digest` passes: 1 hand-recorded digest equal for the new save, the legacy write
  and the replay; 100% of events in their original order; both limit rows refused; both path rows as expected.
- **SC-005**: Every moved caller is listed in the plan with its old location, and every kept variant has a written
  reason.

## Assumptions

- The device flush is always on (planning note §9 Q2 default): saved files are small, and AC02 asks for intact
  replacement. No timing is measured in the paid window.
- MG-1018 removes path defaults that the reader and root finder would otherwise carry; the caller list is confirmed
  against MG-1006's caller map at implement time.
- Qt code keeps `QSaveFile` (already atomic); it is out of scope.
