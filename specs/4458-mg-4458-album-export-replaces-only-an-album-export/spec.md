# Feature Specification: Album export replaces only an album export, and recovers its own leftovers (MG-4458)

**Feature Branch**: `feat/mg-4721-album-export-safe` (built after MG-4721 on the same branch, lead order 4721, 4458, 4478)
**Created**: 2026-12-25
**Status**: Draft
**Input**: Lead message after the Mac run at 7d4177fc14 and research's readings (C:/GIT/MidiGenesis-tmp/research-r/JPEND/J.md
AC-2/AC-3 and J-code.md sentence S2): MG-4721 already replaces only an unchanged earlier export and never touches older
run folders; what remains is that the folders a stopped export leaves beside the target are named and recovered, and that two
exports to one parent folder cannot interleave.

## Background

`ws album export <workspace> --out T --overwrite` (MG-4721) writes the new album into a fresh `<T>.mgtmp-<16 hex>` folder,
checks that T is an unchanged earlier export, moves T aside to a fresh `<T>.mgold-<16 hex>` folder, moves the new folder in
as T, and removes the set-aside copy. If the program is stopped or killed between the two moves, T is missing and the only
old copy is in the `.mgold-` folder. Today the next run neither names nor puts back that folder, so a person may not know
where the old album went, and a later cleanup by hand could delete the only copy. Two exports to the same parent folder at
the same time could also interleave their checks and moves.

## Clarifications

### Session 2026-12-25

- Q: When a stopped export left T missing and one unchanged set-aside copy, should the next run with `--overwrite` put it back and then replace it in the same run? → A: Yes (reversible lead decision): the put-back is always done first and named, and the run then behaves exactly as if T had been there, so `--overwrite` replaces it and a run without it is refused `ws.cli.exists` with T back in place.
- Q: When T is missing and the only set-aside copy fails the unchanged-export check (a person changed or added files in it), what does the export do? → A: It leaves that copy untouched and named, and writes T as a first export (reversible lead decision): the person's changed copy is never moved or removed, and the new album does not overwrite it.
- Q: Where are leftovers named when the export is refused? → A: In the stderr notice; the JSON `leftover_folders` array is part of the success reply only, because every refusal uses the shared error object (reversible lead decision during implement).
- Q: How does a busy refusal end? → A: Like the other album export refusals: the same exit code as `ws.cli.exists`, with the error object `ws.cli.busy` in `--json`, nothing written (reversible lead decision).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A stopped export loses nothing and is put right on the next run (Priority: P1)

A person's export is killed between the two moves. They run the export again. The old album is put back under its own name
first and they are told so; then the export runs as usual.

**Why this priority**: it is the only case where the person's last good copy sits under a name they do not know.

**Independent Test**: start an export with the test-only pause between the two moves, kill it there, then run the export
again; check the output names the put-back folder and the result.

**Acceptance Scenarios**:

1. **Given** T is missing and exactly one `<T>.mgold-<16 hex>` folder beside it passes the MG-4721 unchanged-export check
   and holds every file its manifest.json lists (only a copy that holds every listed file; MG-4721 FR-017), **When** the person runs `album export --out T` (with or without `--overwrite`), **Then** that folder is moved back to T
   before anything else, the notice and the JSON field `restored_folder` name it, and the run then continues exactly as if T
   had been there (without `--overwrite` it is refused `ws.cli.exists`; with it, T is replaced as MG-4721 describes).
2. **Given** T is missing and two or more `.mgold-` folders lie beside it, or the one there fails the check or lacks a
   file its manifest.json lists, **When** the export runs, **Then** nothing is moved back, every such folder is named, and the export proceeds to write T as a first
   export (T is missing), leaving all of them untouched.

### User Story 2 - Leftover run folders are named and never deleted (Priority: P1)

**Why this priority**: a leftover folder can hold the only copy of an album; deleting it silently is data loss.

**Independent Test**: plant a `<T>.mgtmp-<16 hex>` and a `<T>.mgold-<16 hex>` beside T and run the export; both are named
and still hold the same bytes afterwards.

**Acceptance Scenarios**:

1. **Given** any `<T>.mgold-<16 hex>` or `<T>.mgtmp-<16 hex>` folders lie beside T (not made by this run), **When** the
   export runs, whatever its outcome, **Then** a notice and the JSON array `leftover_folders` name every one (sorted), and
   none is changed or removed.
2. **Given** a folder beside T whose name only looks similar (`<T>.mgold`, `<T>.mgold-xyz`, another album's leftovers),
   **When** the export runs, **Then** it is neither named nor touched.

### User Story 3 - Two exports to one folder do not interleave (Priority: P2)

**Independent Test**: hold the first export at its test pause, start a second export to a target in the same parent folder;
the second waits up to 10 seconds and then is refused busy, changing nothing.

**Acceptance Scenarios**:

1. **Given** one export to parent folder P holds P's export lock, **When** a second export to any target in P starts,
   **Then** it waits at most 10 seconds and, if the lock is still held, is refused `ws.cli.busy` (the exit code of `ws.cli.exists`) with
   "another album export to this folder is running; try again when it has finished. Nothing was changed" (owner wording),
   before it writes anything, so nothing is changed.
2. **Given** the lock is free, **Then** the export takes it before anything else (before the leftover listing and its
   first check) and keeps it through the final removal of the set-aside copy.

### Edge Cases

- Recovery happens under the same parent-folder lock, so two runs cannot both put a folder back.
- A put-back that fails (the move is refused) changes nothing more: the run is refused `ws.cli.io` with "the earlier album
  set aside as '<folder>' could not be put back as '<T>': <reason>. Nothing was changed" (owner wording), and nothing is
  deleted.
- A leftover `.mgtmp-` folder is never put back (it may be half written); it is only named.
- The lock name is derived from the parent folder's identity (as MG-1041's swap lock is), so two spellings of one folder
  share one lock.
- The lock cannot be created at all: refused `ws.cli.busy`; nothing changed (conservative).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before its first check, the export MUST list the folders beside T named exactly `<T name>.mgold-` or
  `<T name>.mgtmp-` followed by 16 lower-case hex digits, other than the ones this run made, and name them in a notice and
  the JSON array `leftover_folders` (full paths, sorted by name; in the success reply, since a refusal's JSON is the shared
  error object), with the notice on stderr in every outcome, refusals included; the notice is "note:
  folders left by an earlier export that did not finish are kept: <up to three names> and <N> more" (owner wording; the
  "and <N> more" part only when there are more). It MUST NOT change or remove any
  of them except by FR-002. Where the drive ignores letter case, a folder whose `<T name>` part differs from T's name only
  in letter case (for example `EXPORT.mgold-<16 hex>` beside `--out export`) counts as a leftover too and is named (ALB-081).
  The notice is printed in every outcome, also when the put-back of FR-002 is refused, and it names the other leftovers then
  too (ALB-080).
- **FR-002**: When T does not exist and exactly one leftover `.mgold-` folder exists, it passes MG-4721's unchanged-export
  check (FR-013 there) and it holds every file its manifest.json lists (only a copy that holds every listed file; MG-4721
  FR-017), the export MUST move it back to T first, name it in the notice "the earlier album '<T>' was found
  set aside as '<folder>' after a stopped export and is put back" (owner wording) and the JSON field `restored_folder`, and
  then continue as if T had existed. In every other case nothing is moved back.
- **FR-003**: Every export to a target in parent folder P MUST hold one named process lock for P, derived from P's folder
  identity, from before the leftover listing (before anything is read or written) through the final removal of the
  set-aside copy. It waits at most 10 seconds; otherwise refused `ws.cli.busy` (owner wording in Story 3), nothing changed.
- **FR-004**: MG-4721's second unchanged-export check and its last check on the set-aside copy MUST run under that lock.
- **FR-005**: A test-only pause between the two moves, read only when `MG_TEST_ALBUM_EXPORT_MOVE_GATE` is set, MUST work
  like MG-4721's pauses (writes `<file>.waiting`, waits up to 30 s for `<file>`), so a test can kill the export there.
- **FR-006** (planted tests): each must go red with its own failure when its rule is removed, then green:
  (a, ALB-074) kill between the two moves, then a second run: the old album is back as T with its bytes and named;
  (b, ALB-075) two leftover `.mgold-` folders and no T: nothing moved, both named, both unchanged;
  (c, ALB-076) a leftover `.mgtmp-` beside T: named and kept with its bytes;
  (d, ALB-077) a second export to the same parent while the first holds the lock: refused `ws.cli.busy`, nothing changed;
  (e, ALB-080, Windows) the put-back of a set-aside copy fails because a file in it is held open: refused `ws.cli.io` with
  the put-back sentence, and the leftover notice comes with it and names the other leftover too;
  (f, ALB-081, Windows) a set-aside copy in other letter case (`EXPORT.mgold-<16 hex>` beside `--out export`) is named;
  (g, ALB-085) no T and one set-aside copy that holds every listed file, one of them changed by a person: not put back,
  named, unchanged, and T written as a first export.
  ALB-080 and ALB-081 were added after the outside reading of 12-28 (findings 5a and 5b; red at 36e3411452, green at
  bf9b1a1734); the completeness rule of FR-002 is planted by MG-4721's ALB-082 and ALB-083.
  ALB-085 was added after the outside reading at 2861ecda81 (CHK012); the program kept that rule already, so its red comes
  only from the plant that drops it.

### Lead decisions (reversible)

- J.md AC-1 asked to allow an empty folder and a studio `album.export.manifest.json` folder, and to name 5 offenders.
  MG-4721's stricter rule stays (an empty folder is refused, 3 names); the studio export's own rule is MG-4478.
- J.md AC-2 asked for `.previous-<token>` names; MG-4721's `.mgold-<16 hex>` names are kept.

### Key Entities

- **Leftover folder**: a `<T>.mgold-<16 hex>` (set-aside old album) or `<T>.mgtmp-<16 hex>` (half-written new album) beside
  T, made by an earlier run that did not finish.
- **Parent-folder export lock**: one named process lock per parent folder identity.

## Success Criteria *(mandatory)*

- **SC-001**: After a kill between the two moves and one more run, 100% of the old album's files are back under T with the
  same bytes, and the person is told where they were.
- **SC-002**: In every planted case, no leftover folder loses a file (0 files removed from leftovers).
- **SC-003**: A second export to a busy folder ends within 15 seconds, refused, with nothing changed.
- **SC-004**: Each of the seven planted tests of FR-006 ((a) to (g)) goes red without its rule and green with it.

## Assumptions

- Builds on MG-4721 at its tip (FR-013 check, fresh names, FR-015 seam removal, FR-016 last check).
- The lock follows MG-1041's swap lock (platform NamedProcessLock, bounded wait); no new platform code is needed.
- Windows is the platform of record; the tests run on Windows, Linux and macOS.
