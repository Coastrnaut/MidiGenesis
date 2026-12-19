# Feature Specification: A cleanup states the space available and keeps fragments marked for reuse

**Feature Branch**: `feat/w1-g004-evidence` (ledger id MG-1516)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1516 AC-4: After a cleanup the studio states the space available, and fragments marked
for reuse are kept. Test backlog.cap_0171.ac04_cleanup_reports_space_keeps_reuse [fail: Cleanup reports nothing, or
deletes reuse-marked fragments.]"

## Background

While a musician works a song with the experiment runner, scratch fragments pile up beside the song: partial replies,
trial MIDI clips, cut-out phrases. Some of them the musician wants to reuse later. There is no way to say "keep this one",
and nothing tidies the rest or says how much room the disk has afterwards.

## Clarifications

### Session 2026-12-18

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Which files are fragments? → A: Regular files directly in the workspace's `fragments/` folder; nothing else is ever
  deleted.
- Q: How is a fragment marked for reuse? → A: `fragments mark` writes its name into `fragments/reuse.json`; the list is
  the only mark.
- Q: Are recorded files safe even when unmarked? → A: Yes; any fragment named by the song record's events is kept as
  `kept_recorded`.
- Q: Which "space available"? → A: The bytes available to the user on the workspace's disk, read after the cleanup.
- Q: Is there a dry run? → A: Yes, `--dry-run` reports and deletes nothing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Mark fragments for reuse, then clean up (Priority: P1)

A musician marks one or more fragments of a workspace for reuse, then runs a cleanup. The cleanup removes the other
fragments, keeps the marked ones and every fragment the song record names, and states what it removed, what it kept and
the space available on the disk afterwards.

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `backlog.cap_0171.ac04_cleanup_reports_space_keeps_reuse`.

**Acceptance Scenarios**:

1. **Given** a workspace with four fragments, one marked for reuse, **When** the musician cleans up, **Then** the marked
   fragment is still there byte for byte, the three others are gone, the report lists 3 removed with their total bytes,
   1 kept for reuse, and the space available on the disk as a number of bytes greater than zero.
2. **Given** a song workspace whose record names one fragment, **When** the musician cleans up, **Then** that fragment is
   kept and reported as kept because it is recorded.
3. **Given** a dry run, **When** the musician cleans up with `--dry-run`, **Then** the report lists what would be removed
   and nothing is deleted.
4. **Given** a reuse list that cannot be read, **When** the musician cleans up, **Then** the cleanup is refused and
   nothing is deleted.

### Edge Cases

- No fragments folder: nothing removed, the space available is still stated.
- A marked name with no file: reported under `missing_marked`, never an error.
- A sub-folder inside the fragments folder: left in place and reported as skipped.
- Marking a name that is not a file in the fragments folder, or a name with a path separator: refused.
- Unmarking a fragment: it is removed from the reuse list; the file stays until the next cleanup.
- Files outside the fragments folder are never touched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence fragments mark --workspace DIR --name FILE [--unmark]` MUST add (or remove) the fragment name
  in the workspace's reuse list (`DIR/fragments/reuse.json`, schema `mg.evidence.reuse/1`, names sorted, unique).
- **FR-002**: `mg_evidence fragments cleanup --workspace DIR [--dry-run]` MUST delete only regular files directly in
  `DIR/fragments/` that are neither in the reuse list nor named by a file entry of the workspace's song record (when
  `DIR/record.json` exists), and never the reuse list itself.
- **FR-003**: The cleanup report (`mg.evidence.fragments_cleanup/1`) MUST state `removed` (names and bytes), `freed_bytes`,
  `kept_reuse`, `kept_recorded`, `skipped`, `missing_marked`, `dry_run` and `available_bytes`: the space available to
  the user on the workspace's disk, read after the cleanup.
- **FR-004**: The text output MUST end with one line stating the freed and the available space in bytes and MiB
  (bytes / 1048576, one decimal).
- **FR-004a**: A missing reuse list is an empty list. A dry run fills every field as a real cleanup would, deletes
  nothing, and reads the space available as it is (freed_bytes is what would be freed).
- **FR-005**: An unreadable reuse list, or a song record whose event log cannot be read or trusted (broken chain or
  schema), MUST refuse the cleanup before anything is deleted
  (`evidence.fragments.reuse_unreadable`, `evidence.fragments.record_unreadable`).
- **FR-006**: No network or provider contact.

### Key Entities

- **Fragment**: a file directly in `DIR/fragments/`.
- **Reuse list**: `DIR/fragments/reuse.json`, the fragments the musician keeps.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Marked fragments survive a cleanup unchanged (1 of 1 in the planted case).
- **SC-002**: Every cleanup report states the space available (a whole number of bytes greater than zero).
- **SC-003**: The freed bytes equal the sum of the removed files' sizes.

## Assumptions

- "The studio" in the acceptance is the musician-facing experiment runner here; a studio window for it is out of scope.
- The workspace is a song folder or any folder the musician names; fragments are kept flat in `fragments/`.
- Files under `fragments/` that no record event names are scratch: the runner's song reports (MG-1511, MG-1512,
  MG-1515 and this cleanup) do not count them as record problems. Every other record problem still counts.
- One musician cleans a workspace at a time; a file another program adds during a cleanup may or may not be removed and
  is reported as it was found.
