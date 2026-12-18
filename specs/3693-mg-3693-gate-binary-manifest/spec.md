# Feature Specification: Gate manifest binds compiler version and binary hashes

**Feature Branch**: `feat/mg-3693-gate-manifest` (spec folder `specs/3693-mg-3693-gate-binary-manifest`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3693 Gate manifest binds compiler version and binary hashes. AC-1 each gate manifest
records the full compiler version (cl banner), Qt version, preset, commit, clean-tree flag and the sha256 of every built
executable and DLL. AC-2 a prototype drop's SHA256SUMS can be matched to the gate manifest of the same commit by a command
that reports match, differs or no gate. AC-3 an unreadable compiler version is recorded as unknown, never blank."

## Context

A gate manifest (`.autonomy/evidence/<feature>/<run>/manifest.json`, written by the gate runner) says which commit passed
which steps. It does not say which compiler built that commit or which binaries came out. A prototype drop
(`MidiGenesis-tmp/build-proto-<sha>/`, with a `SHA256SUMS` file listing `<sha256> *bin/<file>`) is built separately by
the integration builder. Today nobody can show that the binaries Music runs from a drop are the same binaries a gate
tested (Codex final handoff, action 13). The Release build uses reproducible linking, so the same commit built with the
same compiler should give the same bytes. This feature makes that comparison possible and records enough to explain a
mismatch.

## Clarifications

### Session 2026-12-18

Autonomous run; each answer is the recommended default, recorded as a reversible lead-agent decision.

- Q: Which files count as built binaries: only the product executables, or every executable and DLL in the Release
  output folder (test programs and copied Qt DLLs included)? → A: Every `.exe` and `.dll` directly in the folder. A drop
  is compared by name, so extra gate entries never hurt, and a narrower list would need a second list to maintain.
- Q: When is the build block refreshed during a run? → A: Each time the manifest is written, so it always describes the
  output folder as the run left it at that point (hashing the folder takes a few seconds).
- Q: How short may the commit taken from a drop folder name be? → A: At least 7 hex characters; it matches a manifest
  whose full commit starts with it. Shorter or non-hex is a refusal (exit 3).
- Q: Which `SHA256SUMS` line forms are accepted? → A: `<64 hex> *<path>` and `<64 hex>  <path>` (binary and text
  marks of sha256sum); any other non-empty line is a refusal naming the line number.
- Q: Which manifest is "most recent" when several passed gates of one commit all differ? → A: The one whose last step
  finished latest (`finished_utc`), then the run id as a tie-break.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The gate manifest says what was built and with what (Priority: P1)

An engineer reads a passed gate's manifest and sees the full compiler version, the Qt version, the preset, the commit,
whether the tree was clean and the sha256 of every executable and DLL the build produced.

**Why this priority**: Without it there is nothing to compare a drop against.

**Independent Test**: Run the gate runner in a planted repository that has a planted build output folder (two
executables, one DLL, one other file) and a planted build cache, with a planted passing step. Read the manifest.

**Acceptance Scenarios**:

1. **Given** a planted build output with `a.exe`, `b.exe`, `q.dll` and `notes.txt`, **When** the gate writes its
   manifest, **Then** the manifest's `build` block lists exactly `a.exe`, `b.exe` and `q.dll`, sorted by name, each with
   its sha256, and not `notes.txt`.
2. **Given** a planted build cache naming a compiler whose version can be read, **When** the manifest is written,
   **Then** `build.compiler_version` holds the compiler's first version line (for MSVC the `cl` banner line) in full.
3. **Given** the manifest, **Then** `build` also holds the Qt version, the preset family, the commit and the clean-tree
   flag, and the existing keys keep their names and order (the block comes after `steps`).

---

### User Story 2 - An unreadable compiler is "unknown", never blank (Priority: P1)

**Why this priority**: A blank field reads as "nothing to say"; "unknown" says the record is incomplete (AC-3).

**Independent Test**: Planted cache naming a compiler path that does not exist, and a run with no build cache.

**Acceptance Scenarios**:

1. **Given** a build cache naming a missing compiler, **When** the manifest is written, **Then**
   `build.compiler_version` is `unknown`.
2. **Given** no build cache at all, **Then** compiler and Qt versions are `unknown`, the binary list is empty and
   `build.output_present` is false.

---

### User Story 3 - Match a drop to the gate of its commit (Priority: P1)

The integration builder or the lead runs one command on a drop folder. It finds the passed gate manifests of the same
commit and reports `match`, `differs` (naming each file that is missing or has another hash) or `no gate`.

**Why this priority**: This is the check the handoff asked for (AC-2).

**Independent Test**: Planted evidence folder with a manifest for commit C and planted drop folders.

**Acceptance Scenarios**:

1. **Given** a drop of commit C whose executables and DLLs all appear in C's passed gate manifest with the same sha256,
   **When** the command runs, **Then** it reports `match`, names the manifest, and exits 0.
2. **Given** a drop of commit C where one DLL has another sha256, or one executable is absent from the manifest,
   **Then** it reports `differs`, lists each such file with both hashes (or "not in the gate"), and exits 1.
3. **Given** a drop of a commit with no passed gate manifest that has a `build` block, **Then** it reports `no gate` and
   exits 2.
4. **Given** a missing or malformed `SHA256SUMS`, or a commit that cannot be determined, **Then** it refuses with a
   reason and exits 3; it never reports `match`.

### Edge Cases

- Several passed gates of the same commit: `match` when any one of them matches all drop binaries; otherwise `differs`
  against the most recent one (latest last-step `finished_utc`, then run id).
- A drop's non-binary files (scripts, README) are not compared. A drop with no `.exe` or `.dll` entry is refused
  (exit 3): there is nothing to match.
- A missing evidence folder means no passed gate: `no gate` (exit 2).
- Binaries in the gate but not in the drop do not make a drop differ (a drop carries a subset).
- A short commit (at least 7 hex characters) in the drop folder name matches a manifest whose full commit starts with
  it; an explicit commit argument overrides the folder name; a shorter or non-hex commit is refused (exit 3).
- A failed or incomplete gate run is never matched (only manifests whose every requested step finished with exit 0).
- A resumed gate keeps one `build` block, refreshed each time the manifest is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every gate manifest MUST carry a `build` block after `steps` (and before `gate_worktree` when present).
  Existing keys keep their names and order.
- **FR-002**: `build` MUST hold `compiler_version`, `compiler_path` (null when not found), `qt_version`, `preset`, `commit`, `clean_tree`, `output_dir`,
  `output_present` and `binaries` [{`name`, `sha256`}].
- **FR-003**: `compiler_version` MUST be the full first version line the build's C++ compiler prints (for `cl`, the
  banner line containing "Version"; otherwise the first line of `--version`). It MUST be `unknown` when no build cache
  exists, the compiler cannot be run or prints no such line, never blank.
- **FR-004**: `qt_version` MUST be the version of the Qt package the build cache names, else `unknown`.
- **FR-005**: `binaries` MUST list every file ending in `.exe` or `.dll` directly in the preset family's Release output
  folder, sorted by name, with its sha256; nothing else.
- **FR-011**: The build block MUST be recomputed each time the manifest is written.
- **FR-006**: `clean_tree` MUST be the opposite of `worktree_dirty`; `commit` equals `source_revision`.
- **FR-007**: A drop-match command MUST read a drop folder's `SHA256SUMS`, take the commit from an argument or the folder
  name `build-proto-<sha>`, read the passed gate manifests with a `build` block for that commit from an evidence folder
  (default `.autonomy/evidence`), and report `match` (exit 0), `differs` (exit 1) or `no gate` (exit 2), with the
  manifest path and each differing file.
- **FR-008**: The command MUST refuse (exit 3) on a missing drop folder, a missing `SHA256SUMS`, a drop with no `.exe`
  or `.dll` entry, a line that is not
  `<64 hex> *<path>` or `<64 hex>  <path>` (naming the line number), or no commit of at least 7 hex characters; it MUST
  never report `match` then.
- **FR-009**: Both parts MUST stay offline, run no build, never write the evidence folder or the drop, and add no
  Python.
- **FR-010**: Tests MUST use planted repositories, build outputs, caches, evidence and drops only; no real gate run.

### Key Entities

- **Build block**: compiler and Qt versions, preset, commit, clean-tree flag, output folder and binary hashes of one
  gate run.
- **Drop**: a folder `build-proto-<sha>` with `SHA256SUMS` (`<sha256> *<relative path>` lines).
- **Match result**: `match`, `differs` or `no gate`, with the manifest used and the differing files.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted run, 100% of the planted executables and DLLs, and no other file, appear in the manifest
  with correct hashes.
- **SC-002**: In every planted case without a readable compiler, the recorded version is `unknown` (0 blank values).
- **SC-003**: The four planted drop cases give `match`, `differs`, `no gate` and a refusal, with exit codes 0, 1, 2 and 3.
- **SC-004**: The existing gate manifest tests still pass, with only the added `build` key in their expected key lists.

## Assumptions

- The Release output folder is `build/<preset family>/Release`, as the gate's other steps already use.
- The C++ compiler's full path is read from the family's generated compiler record (the cache entry under the presets
  is the bare name `cl`); the Qt package folder from the cache (`Qt6_DIR`).
- Comparing by file name inside `bin/` is enough; drops place all binaries in one `bin/` folder.
- The command is a CMake script, like the gate itself; the matching does not need to be fast.
- Nothing on this branch is pushed before 09:30 EST on 2026-12-18 (the 09:00 gate uses the gate runner).
