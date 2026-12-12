# Feature Specification: DAW host scripts moved to tools/daw; installed tree works without a checkout (MG-1020)

**Feature Branch**: `round8/mg-1018-1022-resources` (group G5; spec folder bound by `mg_ledger bind MG-1020`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1020 (Round 8 F07-5). Move the Lua and Ableton host scripts to tools/daw; owner cmake
updates; install tree test outside the checkout; docs-absence trace with a planted negative. Acceptance R8F07-AC04
(part), AC05. Dependency MG-1018."

Sources: round8-plan.md (MG-1020 entry), round8-master-plan.md R8F07 and R8F07-AC04/AC05, planning note
`F07-canonical-resources.md` on `round8/plan-f07-f08` §2.4, §3.0 layout, §4 item 5, §8 AC04/AC05 and open question 5
(folded in). The fold register has no row naming MG-1020.

## Clarifications

### Session 2026-12-09

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default.

- Q: Which song does the install test generate? → A: The `techno` preset, seed 7 (a shipped preset, fast to generate);
  the build-tree CLI makes the reference file with the same arguments in the same test.
- Q: Is the install test part of every test run or a manual step? → A: A registered test (`cli.r8_install_tree_offline`,
  timeout 900 s) in the normal suite; it installs into its own scratch folder under the build folder, so it never
  shares files with other tests.
- Q: Which export does "exports MIDI" mean? → A: `midigenesis midi-export` of the generated file into a scratch folder;
  pass means exit 0 and at least one `.mid` file written there.
- Q: Does the install prefix need a non-ASCII character? → A: Yes (lead decision 2026-12-12: fix it, do not
  narrow it). The first implementation found that `cmake --install` into such a prefix fails in the Qt attribution step
  (finding F-1020-1, cmake/qt_attribution.cmake) and tested a prefix with spaces only. The step is fixed and the test
  installs twice: into a prefix with spaces, and into one with spaces and non-ASCII characters, some of them outside
  every single-byte Windows code page. No machine code page or system setting is changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The owner runs the DAW import checks from tools/daw (Priority: P1)

The owner qualifies exported MIDI in REAPER and Ableton Live with the existing owner scripts. The REAPER script and the
Ableton control surface the hosts load are tools, not documentation, so they live under `tools/daw/`; the owner commands
find them there, and the dry runs print the new paths.

**Why this priority**: docs are being cut (Round 8 doc budget); the owner scripts must not depend on a docs folder.

**Independent Test**: the existing owner-tools dry-run test passes with the moved scripts; the moved files keep their
bytes (digest equal to the pre-move Git blob digest, hand-entered).

**Acceptance Scenarios**:

1. **Given** the moved scripts, **When** the REAPER owner command runs in dry-run mode, **Then** it names
   `tools/daw/reaper_import_check.lua` and starts nothing.
2. **Given** the Ableton owner command in stage mode against a planted Live folder, **When** it stages the control
   surface, **Then** the staged `__init__.py` is the bytes of `tools/daw/ableton/MidiGenesisCheck/__init__.py`.
3. **Given** the no-Python-tooling rule, **When** it scans the repository, **Then** the Ableton host Python is allowed
   at its new path as a declared host-required exception and nowhere else.

---

### User Story 2 - An installed MidiGenesis works with no checkout nearby (Priority: P1)

A user installs MidiGenesis into a folder whose path has spaces and non-ASCII characters, opens a command prompt in an unrelated folder, and
generates and exports a song offline. Nothing in the checkout or the Qt folder is on the path. (R8F07-AC05.)

**Why this priority**: resources are embedded or installed; an installed product must never reach back into the
source tree.

**Independent Test**: install into two scratch folders (spaces; spaces and non-ASCII characters), run each installed CLI
from another scratch folder with a minimal search path, and compare its output with the build-tree CLI.

**Acceptance Scenarios**:

1. **Given** an install into `<scratch>/mg install tree` and one into the same name with non-ASCII characters added,
   **When** each installed CLI generates a song offline (preset
   `techno`, seed 7) from an unrelated folder, **Then** it exits 0 and the MIDI file equals byte for byte the file the build-tree
   CLI makes with the same arguments.
2. **Given** that song, **When** the installed CLI exports it to MIDI files in a folder, **Then** it exits 0 and the
   export folder holds the exported MIDI file.
3. **Given** the two installs, **When** the test ends, **Then** one installed-tree manifest per install (relative path,
   size and SHA-256 of every installed file) is written, both name the same files, and the file count is printed.

---

### User Story 3 - Docs dependencies of the installed product are caught (Priority: P2)

A maintainer wants proof that the product paths above read nothing from a docs folder, and that a docs dependency
would be reported. (R8F07-AC04, product subset; the full trace belongs to the F41/F42 qualification.)

**Independent Test**: the same runs are judged by one rule; a planted run that takes an input under `docs/` breaks it.

**Acceptance Scenarios**:

1. **Given** the installed runs of Story 2, **When** the docs-absence rule judges them, **Then** each exits 0 and no
   output names a `docs/` path.
2. **Given** a planted run whose input file lies under a `docs/` folder that does not exist in the scratch area,
   **When** the same rule judges it, **Then** the rule reports a docs dependency for that run (planted negative caught).

### Edge Cases

- The minimal search path is the operating system folders only: on Windows the Windows and System32 folders, on Linux
  and macOS `/usr/bin` and `/bin`; the Unicode folder name is kept on every platform.
- If the install step itself fails, the test fails at once with the install exit code and the end of its log; no
  product run is judged.
- Old records, the lab inventory and closed specs that name the old script paths are history and are not rewritten.
- The install step deploys Qt next to the binaries; the test never adds the Qt folder to the search path.
- The test writes only inside its scratch folder; it never touches the checkout, out/ or the holdout.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The REAPER script and the Ableton control surface MUST move with bytes unchanged to
  `tools/daw/reaper_import_check.lua` and `tools/daw/ableton/MidiGenesisCheck/__init__.py`.
- **FR-002**: The owner REAPER and Ableton commands (run, dry-run message, stage copy and their header comments) MUST use
  the new paths.
- **FR-003**: The no-Python-tooling rule MUST allow the Ableton host Python at its new folder with the same
  host-required reason, and no longer name the old folder; its self-test MUST use the new path.
- **FR-004**: Product-facing references (DAW report check comments, scripts/README.md) MUST name the new paths.
- **FR-005**: A test MUST install the product into a scratch folder whose path has spaces, and into one
  whose path has spaces and non-ASCII characters, and run each installed CLI from an unrelated folder with a search path holding only the operating system folders: offline
  generate (fixed preset and seed) and MIDI export exit 0, and the generated file equals the build-tree CLI's file.
- **FR-006**: The test MUST write one installed-tree manifest per install (relative path, size, SHA-256 per file) in its
  scratch folder and MUST fail when the two installs hold different files.
- **FR-007**: The test MUST judge every installed run with the docs-absence rule (exit 0 and no output naming `docs/`)
  and MUST show that a planted run with an input under `docs/` is caught by that rule.

### Key Entities

- **Installed-tree manifest**: text file, one line per installed file: relative path, size, SHA-256.
- **Docs-absence rule**: run passes when it exits 0 and neither stdout nor stderr contains `docs/` or `docs\`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 moved scripts keep their pre-move digests.
- **SC-002**: the installed CLI's generated MIDI equals the build-tree CLI's (2 of 2 byte-identical, one per install
  prefix) from an unrelated folder.
- **SC-003**: 4 of 4 installed product runs (generate and export per prefix) pass the docs-absence rule; 2 of 2 planted
  docs dependencies are caught.
- **SC-004**: the owner-tools dry-run test passes unchanged in outcome after the move.

## Assumptions

- Depends on MG-1018 (resources tree); the install needs no resource files today (all embedded), so AC05 proves the
  installed binaries never look at a checkout.
- Docs-absence method (planning note open question 5, default): run from a folder with no docs and judge outputs, plus
  a planted negative; no file-open tracing tool.
- Owner host qualification itself (REAPER, Live) is not run; it needs the owner's hosts.
- Builds and tests only through the token wrappers.
