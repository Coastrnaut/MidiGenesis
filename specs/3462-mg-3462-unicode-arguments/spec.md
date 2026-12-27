# Feature Specification: Programs accept file paths with any letters on Windows

**Feature Branch**: `feat/mg-3462-unicode-args`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3462 (ledger). On Windows, midigenesis, midigenesis_mcp and midigenesis_visualhost read their command line
in the old system code page, so a path whose folder name holds letters outside it (Polish "Zażółć", Japanese "日本語")
arrives broken and the run ends with exit 2 "No mapping for the Unicode character". The rest of the program reads paths
as UTF-8. midigenesis_ws already reads the full command line; mg_repo_check already runs with UTF-8 as its code page
(MG-3448). Source: row T of converge pass A, finding F-1020-1.

## Clarifications

### Session 2026-12-18

- Q: Which programs are in scope: only the four named, or every Windows program of the repository? → A: Only
  midigenesis, midigenesis_mcp, midigenesis_visualhost and mg_repo_check (the ledger's scope); midigenesis_ws already
  works; other programs (studio, mg_ledger, mg_evidence) are left for a later id if a fault is found.
- Q: Does the console text encoding change? → A: No. The programs keep writing the same bytes; only how arguments are
  read changes, so ASCII output stays byte-identical.
- Q: What does the test do on a Windows version that cannot run a program with UTF-8 as its code page? → A: Nothing
  special: such versions are not supported (Windows 10 1903 or later is), and the test fails there as it would show the
  fault.

### Session 2026-12-23

- Q: What exactly does "byte-identical for ASCII paths" compare (independent reader aa4d)? → A: The same input in an ASCII
  folder and in the planted folder: midi-export writes byte-identical files and validate gives the same exit code and
  output (plan Test design steps 2 and 3).
- Q: How is FR-004 ("every program's output stays as before") checked (independent reader aa4d)? → A: For ASCII paths the
  exit codes and outputs of the six runs of SC-001 stay as before; the test compares validate and midi-export in an ASCII
  folder with the planted folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song folder with a non-English name works in the command-line program (Priority: P1)

A person keeps songs in a folder named in their own language, for example `C:\Muzyka\Zażółć 日本語`. They validate an
MGL file there, generate a song into it and export its MIDI files into it. Today each of these stops with exit 2 and a
message about an unmapped Unicode character.

**Why this priority**: the command-line program is the main way songs are made and exported; a broken path stops the
work completely and the message does not say why.

**Independent Test**: plant a folder with such a name, run the three commands with absolute paths into it, and check the
exit codes and the files written.

**Acceptance Scenarios**:

1. **Given** an MGL file in a folder whose name holds Polish and Japanese letters, **When** `midigenesis validate FILE`
   runs with the file's absolute path, **Then** it ends with exit 0 and the same output as for the same file in an ASCII
   folder.
2. **Given** that folder, **When** `midigenesis generate --out FILE` writes a song file there, **Then** it ends with
   exit 0 and the file exists under that exact name.
3. **Given** a song in that folder, **When** `midigenesis midi-export --dir DIR` exports into a sub-folder of it,
   **Then** it ends with exit 0 and the MIDI files exist there.

---

### User Story 2 - The MCP server, the visual host and the repository checker accept the same folder (Priority: P2)

The same person points the MCP server at that folder as a project root, runs the visual host with a package under it
and checks a package with mg_repo_check.

**Why this priority**: the same fault in the other programs makes the folder usable in one place and broken in another.

**Independent Test**: the same planted folder is given to each program; each one reads the path as written (shown by
its own output naming the folder, or by its normal answer for that input) and none ends with the Unicode mapping error.

**Acceptance Scenarios**:

1. **Given** the planted folder, **When** `midigenesis_mcp --root FOLDER --print-config` runs, **Then** it ends with
   exit 0 and the printed root is the folder's exact name.
2. **Given** a path under the planted folder, **When** midigenesis_visualhost receives it, **Then** its answer is the
   one it gives for that input in an ASCII folder (for example "library could not be loaded" for a missing library),
   naming the path with its letters intact, never the Unicode mapping error.
3. **Given** a package under the planted folder, **When** mg_repo_check checks it, **Then** the check reads it as it
   reads the same package in an ASCII folder.

### Edge Cases

- Plain ASCII paths: all output stays byte-for-byte as before.
- Linux and macOS already pass arguments as UTF-8 bytes: nothing changes there, and the test still runs there.
- A name with letters only some code pages hold (Polish "ó" is in the Western code page, "ż" is not) and letters none
  of them hold (Japanese): both work.
- Text the programs print (paths in messages, JSON) is written as UTF-8, as it is today for paths read from files.
- Older Windows versions that cannot switch a program to UTF-8 keep today's behaviour; the supported Windows versions
  (10 version 1903 and later) all can.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On Windows, midigenesis, midigenesis_mcp and midigenesis_visualhost MUST receive every command-line
  argument as UTF-8 text holding exactly the letters the person typed, whatever the system's language settings.
- **FR-002**: Every path these programs build from an argument MUST name the same file or folder the person gave,
  including names with letters outside the system code page.
- **FR-003**: mg_repo_check MUST keep the same behaviour (it already reads arguments as UTF-8) and be covered by the
  same test.
- **FR-004**: For ASCII paths, the exit codes and outputs of the six runs of SC-001 MUST stay as before; the test compares
  validate and midi-export in an ASCII folder with the planted folder.
- **FR-005**: Other programs are out of scope (Clarifications); midigenesis_ws, which already reads the full command line, MUST stay unchanged.
- **FR-006**: A CTest MUST plant a temporary folder whose name holds Polish and Japanese letters under the build tree,
  run validate, generate --out and midi-export --dir of midigenesis, midigenesis_mcp --root, midigenesis_visualhost and
  mg_repo_check against it, and fail on any exit code, missing file or Unicode mapping error that differs from the
  expectation; it removes its folder at the start of each run and touches nothing outside it.
- **FR-007**: The Qt-free core stays Qt-free; no core code changes are needed for this feature.

### Key Entities

- **Planted folder**: a temporary folder under the test's build folder named with Polish and Japanese letters
  (`Zażółć 日本語`), holding an MGL file, a generated song, an export sub-folder and a small package.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 program runs against the planted folder (validate, generate, midi-export, MCP root, visual host,
  repository checker) give the expected exit code; today at least the four midigenesis/MCP/visual-host runs fail.
- **SC-002**: 0 runs print "No mapping for the Unicode character".
- **SC-003**: For the same input in an ASCII folder and in the planted folder, midi-export writes byte-identical files and
  validate gives the same exit code and output (plan Test design steps 2 and 3).

## Assumptions

- The supported Windows versions can run a program with UTF-8 as its code page (Windows 10 1903 or later, Windows 11).
- The fix follows the pattern already in the repository for mg_repo_check (MG-3448) or the wide entry point of
  midigenesis_ws; the plan chooses.
- The visual host's real rendering needs the projectM library, which tests do not have; the visual host is shown to read
  the path correctly by its answer for a missing library or package, which names the path.
