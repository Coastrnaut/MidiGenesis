# Feature Specification: Byte-equal release-folder manifest (MG-1012, F27-B)

**Feature Branch**: `round8/mg-1011-1014-buildci` (Round 8 group G3, spec directory `specs/1012-mg-1012-byte-equal-release-folder-manifest`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1012 (F27-B): a byte-equal release-folder manifest ("sha256  size  path", sorted, the
bin-root manifest format) from two clean Release builds of one commit in two different folders, checked by a CI job.
/Brepro is already on, yet the MG-769 same-version rebuild matched only 1 of 8 binaries. Opt-in reproducible-paths
option (source and binary roots trimmed from the binaries), default off so default Windows outputs do not change; a
manifest tool with write, compare, check and scan modes; a planted-folder CTest; a manual windows-ci repro job. Fold in
research findings FB-013 (byte-reproducible build) and FB-014 (the evidence record hashes all 46 release-folder files
and records the Qt version string, not a flag). Paid window: no CI triggered, nothing pushed, freeze worktree, bin-root
and out/r6-evidence never read; localisation on real rebuilds is WIN work; fixed build root is post-X06 only."

## Background

- cmake/MidiGenesisCompilerFlags.cmake compiles, links and archives with /Brepro (lines 28, 50, 52 at the freeze
  commit). Release has no debug information, so no PDB path should be in the images.
- MG-769 T017 rebuilt the freeze commit in a second detached worktree (a different absolute path). Of the 8 compared
  programs only mg_evidence_poll matched (planning note F27 §5, lead answer 2026-12-09).
- The gate's `repro` action rebuilds twice in the same folder and hashes two files; it never tests a second path.
- The recorded bin-root manifest (docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt) lists 46 files
  (10 programs, Qt, FFmpeg and runtime DLLs, plugin folders) as "sha256  size  path", sorted, after one header line.
- FB-013 (research findings backlog at c26ed7ecb): two clean builds in different folders should give a byte-equal
  manifest, checked in CI. FB-014: the evidence record hashes 8 tools only and its "qt" field is a flag; it should list
  every release-folder file with sha256 and record the Qt version string (6.11.1 at the freeze); a planted changed DLL
  must be refused.
- Suspected causes (hypothesis until localised): absolute source/binary root strings, names derived from source paths,
  generated sources (moc, rcc, configure-time headers), tool timestamps that ignore /Brepro.

## Clarifications

### Session 2026-12-09

Autonomous run (CLAUDE.md: no blocking questions); each answer is the recommended option, a reversible decision.

- Q: Should the path-trimming flags be on by default? → A: No. They sit behind an opt-in option, default off, so every
  default Windows build stays byte-identical to today's (freeze rule, paid window). The option is switched on by the
  repro CI job and, after the WIN localisation proves it, for the post-X06 study build; making it the default is a
  later decision recorded with that proof.
- Q: Does this feature change the evidence record that mg_evidence writes (FB-014)? → A: Not its code. The record
  writer is under tools/evidence (shared file order S9, owned by other groups) and is the RC1 runs' tool during the
  paid window. This feature delivers the FB-014 fields as a manifest the record can embed: every file of the release
  folder with sha256 and size, and the Qt version string read from the folder's Qt6Core, plus a check mode that
  refuses a folder that does not match. Wiring the fields into the record is a follow-up for the tools/evidence owner
  after X06 (named in the report, not done here).
- Q: Which files form the "release folder" manifest? → A: Every regular file under the folder, recursively, except
  build by-products that are never shipped (.pdb, .ilk, .exp, .lib, .iobj, .ipdb, .obj, .log, .map, .txt and the
  Testing/ folder); for the bin-root that is the 46 .exe/.dll files.
- Q: How often does the repro CI job run? → A: Manually (workflow_dispatch) at first; the owner decides on a nightly
  or per-push cadence (planning note F27 §11 item 8). It never runs during the paid window.
- Q: How is "the record's file list equals the 46-file manifest" shown without reading the bin-root? → A: The check
  mode parses the committed bin-root manifest (46 entries, header accepted) and compares it with a manifest the tool
  writes; on real folders this runs after the window. The planted tests prove the comparison and refusal logic.
- Q: In what order are manifest lines sorted? → A: By the relative path's bytes (ASCII order, upper case before lower
  case), as in the committed bin-root manifest (Qt6Core.dll before avcodec-61.dll); "/" separates folders.
- Q: Does the repro job fail when the scan finds a root string but the manifests are equal? → A: No. Only manifest
  equality decides the job; the scan of both roots is printed as information to guide the WIN localisation.
- Q: Does the repro job use the compiler cache? → A: No. Both builds compile from scratch without a cache, so a cached
  object can never hide a difference; the job limit is 240 minutes and it runs only on manual request.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two clean builds in different folders give the same manifest (Priority: P1)

A maintainer (or the post-X06 study freeze) builds one commit twice in two different folders and needs proof that the
shipped release folder is byte-identical, so that the bin-root bytes are not the only identity of what ran.

**Why this priority**: FB-013; the RC1 rebuild matched 1 of 8 binaries and custody rests on the kept bin-root.

**Independent Test**: the manifest tool writes a manifest for each folder and compares them; the planted test proves
equal folders compare equal and a one-byte change is named.

**Acceptance Scenarios**:

1. **Given** two folders with identical files, **When** both manifests are written and compared, **Then** the two
   manifests are byte-equal and the compare passes.
2. **Given** two folders where one file differs by one byte, **When** compared, **Then** the compare fails and names
   that file's path (no stale comparison).
3. **Given** a manual run of the repro CI job, **When** it builds the commit in two folders with the reproducible-paths
   option on and compares the manifests, **Then** it passes only on byte-equality and uploads both manifests and the
   list of differing files when it fails.

---

### User Story 2 - A release folder is checked against its recorded manifest (Priority: P1)

A reviewer needs to know that a folder used for runs is exactly the recorded one: every file listed, none extra, each
sha256 and size equal, and the Qt version recorded as a version string (FB-014).

**Why this priority**: FB-014: the record covers 8 tools only and records Qt as a flag.

**Independent Test**: planted folder plus manifest: unchanged passes, a changed DLL, an extra file and a missing file
are each refused with the path named; the Qt version is read as a version string.

**Acceptance Scenarios**:

1. **Given** a folder and the manifest written from it, **When** the check runs, **Then** it passes and reports the
   number of files and the Qt version (for example 6.11.1).
2. **Given** a planted changed DLL, **When** the check runs, **Then** it fails and names the DLL.
3. **Given** the committed bin-root manifest, **When** the check parses it, **Then** it reads 46 entries in sorted order.
4. **Given** a folder without Qt6Core, **When** the manifest is written, **Then** the Qt line says "none".

---

### User Story 3 - Path leaks can be located (Priority: P2)

A maintainer localising differences (WIN step) needs to know which files contain the build or source root.

**Why this priority**: the fix per cause class needs localisation first; the scan is the tool for it.

**Independent Test**: a planted file containing a root path in UTF-8 and one in UTF-16LE are both named by the scan.

**Acceptance Scenarios**:

1. **Given** a folder where one file contains the root string in UTF-8 and another in UTF-16LE, **When** scanned for
   that root, **Then** both files are named with the encoding; clean files are not named.

---

### User Story 4 - Reproducible-paths option (Priority: P2)

A maintainer turns on one option to build without absolute roots in the binaries, without changing any default build.

**Independent Test**: the configure check confirms the option is off by default and that, when on, the trimming flags
appear only in the repro block and no optimisation, /fp or warning flag changes.

**Acceptance Scenarios**:

1. **Given** a default configure, **When** the compile flags are listed, **Then** no trimming flag is present.
2. **Given** the option on, **When** the flags are listed, **Then** the source and binary roots are trimmed (MSVC),
   or mapped (GCC/Clang), and the optimisation, /fp and warning flags are unchanged.

### Edge Cases

- File names with spaces or in subfolders: paths are relative with "/" separators, sorted by byte order.
- Empty folder: write refuses (no vacuous manifest).
- The tool never reads out/r6-evidence or the freeze worktree; it refuses a folder path inside out/r6-evidence or
  out/r6-holdout.
- Qt6Core present but without a version string: Qt line "unknown", reported, not a failure of write.
- Line endings: manifests are written with "\n" only, so they compare byte-equal on every host.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A manifest tool MUST write, for a given folder, a header line `release_manifest qt <version|none|unknown>
  (sha256  size  path, sorted)` followed by one line per file `<sha256>  <size>  <relative path>`, sorted by the relative path's bytes (ASCII order),
  covering every regular file except the excluded by-products (Clarifications), with "\n" line endings and no absolute
  path, host name or time in the content.
- **FR-002**: The tool MUST compare two manifests and pass only when they are byte-equal; otherwise it MUST name every
  path that is missing on one side or differs in sha256 or size.
- **FR-003**: The tool MUST check a folder against a recorded manifest (its own format or the bin-root format with its
  header) and fail, naming the path, on a changed, missing or extra file.
- **FR-003a**: The tool MUST parse a recorded manifest alone and report its entry count, failing on a line that is
  not "sha256  size  path" or on entries out of byte order.
- **FR-004**: The tool MUST scan a folder for given root strings in UTF-8 and UTF-16LE (case-insensitive drive letter,
  both slash directions) and name each file and encoding found; the scan reports, it does not decide repro pass.
- **FR-005**: The Qt version MUST be read from the folder's Qt6Core library (its "Qt X.Y.Z (" build string) and
  written as the version string, never as a flag.
- **FR-006**: An option for reproducible paths MUST exist, default OFF; when ON it adds only path-trimming compile
  options (MSVC: trim the source root and the binary root; GCC/Clang: map both roots to fixed names) and, only when
  debug information is linked, a file-name-only PDB reference. It MUST NOT change optimisation, /fp or warning flags.
- **FR-007**: The tool MUST refuse folders under out/r6-evidence, out/r6-holdout or the freeze worktree path.
- **FR-008**: A CTest test `build.repro_manifest` MUST run the planted cases: equal pair equal; one-byte change named;
  changed DLL, missing file and extra file refused by check; UTF-8 and UTF-16LE root strings named by scan; Qt version
  6.11.1 read from a planted Qt6Core; the committed bin-root manifest parsed as 46 sorted entries; refused folder under
  out/r6-evidence (path only, never created or read); the option is declared OFF in the source and the
  repro block adds no optimisation, /fp or warning flag (source check; a configure is not needed).
- **FR-009**: windows-ci MUST gain a manual-only repro job (limit 240 minutes, no compiler cache) that checks out one
  commit into two folders of different path lengths, builds Release in each with the option ON, writes and compares the manifests, and uploads both
  manifests and the differing-path list; it is not a test job of push runs and does not run on push.
- **FR-010**: The gate's repro action and the MG-769 record, amendments and frozen bin-root manifest are not changed.
- **FR-011**: Evidence: the ctest output of `build.repro_manifest` (every planted case line and the pass line) from the
  slot Release tree, named in the feature report with the branch head SHA.

### Acceptance traceability

| Source | Requirement | Test |
|---|---|---|
| FB-013 / proposed R8F27-AC07 (two folders, byte-equal manifest, checked in CI) | FR-001, FR-002, FR-006, FR-009 | build.repro_manifest T1, T2, T11; repro-release job (post-window) |
| FB-014 (all release-folder files hashed, Qt version string, planted changed DLL refused) | FR-001, FR-003, FR-003a, FR-005 | T3, T4, T5, T6, T8 |
| Custody (bin-root, out/r6-evidence, freeze worktree untouched) | FR-007, FR-010 | T9 |
| Path-leak localisation (WIN) | FR-004 | T7 |

### Key Entities

- **Release manifest**: header with Qt version; sorted entries (sha256, size, relative path).
- **Recorded manifest**: a release manifest or the bin-root format (header `bin_root ...`), read as entries.
- **Scan finding**: file path, encoding (utf-8 | utf-16le), root string.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `build.repro_manifest` passes with all planted cases (at least 9) behaving as FR-008 states.
- **SC-002**: The committed bin-root manifest is read as exactly 46 entries.
- **SC-003**: The option is declared OFF, so a default configure adds 0 trimming flags (Windows outputs of default
  builds unchanged).
- **SC-004**: After the paid window, the repro job on one commit reports byte-equal manifests, or lists every
  differing file for the WIN localisation (lead; not run during the window).
- **SC-005**: 0 changes to optimisation, /fp or warning flags (governance.r7_fp_flags still passes).

## Assumptions

- `/d1trimfile:` is an undocumented MSVC option; the WIN localisation confirms it on the installed toolset. If it is
  refused, the fixed build root (post-X06 study build only) stays the fallback.
- Names derived from source paths inside binaries may remain after trimming; the scan and the repro job disclose them.
- Acceptance references: R8F27 repro item (proposed R8F27-AC07, added to the master plan in the amendment window),
  FB-013, FB-014. Plan entry MG-1012 in docs/lab/engineering/rounds/round8/round8-plan.md. Shared files S3 (after
  MG-1011) and S5 (first writer: MG-1012 -> MG-1013).
