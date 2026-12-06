# Feature Specification: Hashed evidence bundle

**Feature Branch**: `feat/mg-873-790-ledger-b-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-791 (R6-079), theme T16 (Autonomous evidence pipeline), Round 6 autonomous evidence pipeline; kind build;
cost offline. Informs paper reasons C20-R4, C19-R1; moves no claim reason. Builds on MG-786's orchestrator
(`scripts/experiments/evidence.py`).

## Divergence note

pre-built before MG-769; pass needs the frozen-build run after MG-769, in bulk through MG-786. Specify..implement ran
and the named tests pass on development fixtures (planted roots, synthetic run folders and the slot's Release binaries,
never of record). The run of record (a bundle of the MG-786 pipeline run on the R6-230 evidence build, evidence
`tests/r6/pipeline/bundle/golden-manifest.json` regenerated from it) stays the only open task.

The ledger scope names `scripts/r6/pipeline/bundle.py` and `bundle.py verify`. The owner renamed scripts/r6 to
scripts/experiments on 2026-12-05 and asked for the experiment Python in as few files as reasonable, so the bundle is
two commands of the existing orchestrator: `python -I scripts/experiments/evidence.py bundle <run-dir>` and
`python -I scripts/experiments/evidence.py verify <bundle>`.

## Why

A result is only checkable later if the exact files that produced it can be hashed and compared, and if the hash does
not change just because the run happened at another time, on another machine or in another folder (Sandve et al. 2013,
doi:10.1371/journal.pcbi.1003285, rule 10: provide public access to scripts, runs and results; reproducible builds
practice: fixed timestamps and order make archives byte-identical). The bundle therefore separates the content (what
the run found) from the environment (when, where and with which exact binaries it ran).

**Who**: the lead and the paper pipeline, which cite one content root per run; anyone re-checking a bundle later.

## Definitions

- **Run folder**: the output folder of one `evidence.py run-all` run (plan.json, summary.json, run.log, one `E-NN`
  folder per run entry and the files MG-789 and MG-790 add).
- **Content part**: every run-folder file in canonical form (below) with every volatile value removed.
- **Environment part**: the volatile values: the whole-file environment files (run log, journal, resume record,
  self-check probe record), and the raw copy of every file whose canonical form differs from its bytes (these hold
  start and end UTC, durations, host name, absolute paths, process ids and executable hashes), plus `environment.json`
  (host name, Python version).
- **Volatile value**: a JSON member whose key is in the volatile key list (contracts/bundle.md), a JSON string that
  holds an ISO 8601 UTC timestamp or an absolute path, and in text files every ISO timestamp and absolute path.
- **Canonical form**: UTF-8, LF line endings; JSON re-serialized with sorted keys, two-space indent and floats rounded
  to 12 significant digits; JSON-lines files one compact sorted-key object per line; other text with timestamps and
  absolute paths replaced by `<utc>` and `<path>`; binary files (for example MIDI) unchanged.
- **Bundle**: a deterministic zip (`bundle.zip` in the run folder unless `--out` names another file): entries in sorted
  path order, every timestamp 1980-01-01 00:00:00, permissions 0644, stored (no compression), holding `content/...`,
  `environment/...` and `bundle-manifest.json`. `bundle-manifest.json` is also written beside the zip.
- **Content root**: sha256 of the canonical content manifest (the sorted list of content paths with size and sha256).
  **Environment root**: the same over the environment part, recorded separately.

## Clarifications

### Session 2026-12-05

- Q: Separate bundle.py or commands of evidence.py? → A: Commands of evidence.py (owner 2026-12-05: experiment Python in as few files as reasonable); the ledger's file name is historical.
- Q: Is the bundle built automatically by run-all? → A: Yes, as the last step of `run-all` (after the summary), and on demand with `evidence.py bundle <run-dir>`; both give the same bytes.
- Q: Which hash identifies a run in the paper? → A: The content root only; the environment root is recorded for audit and never compared between runs.
- Q: What does verify do with a mismatch? → A: Exit 0 with outcome `bundle_mismatch` and every mismatching or missing file named; outcome `verified` when every hash and both roots match. Exit 3 for an unreadable or non-zip bundle, 5 for a bundle without a valid manifest, 2 for bad arguments (R6-061 classes only).
- Q: Does verify need the run folder? → A: No. It checks the zip alone (every entry against the manifest, both roots recomputed, no unlisted entry); re-bundling the run folder and comparing content roots is the reproduction check of User Story 1.
- Q: Which files are environment files as a whole? → A: The run log, the journal (MG-789), the resume record (MG-789) and the self-check probe record (MG-790): they describe how and when the run happened, so they never enter the content part.
- Q: Does the bundle contact anything or change the run folder's files? → A: No. It only reads the run folder and writes the zip and its manifest (each atomically); offline, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same run gives the same bundle (Priority: P1)

The lead bundles a run folder twice (or bundles a copy of it in another folder, at another time) and gets byte-identical
zips, so the content root can be cited.

**Why this priority**: without byte identity no later check can tell a changed result from a re-zipped one.

**Independent Test**: `governance.r6_bundle_canonical` runs a planted pipeline twice into two folders of the same name
under different parents and bundles each run twice.

**Acceptance Scenarios**:

1. **Given** one run folder, **When** it is bundled twice, **Then** the two zips are byte-identical.
2. **Given** two uninterrupted runs of the same planted registry in different parent folders and at different times,
   **When** each is bundled, **Then** their content roots are equal (their environment roots may differ).
3. **Given** a bundle, **When** its zip entries are listed, **Then** they are in sorted path order, every timestamp is
   1980-01-01 00:00:00, every entry is stored and has permissions 0644, and JSON content files have sorted keys and LF
   line endings.

---

### User Story 2 - A changed byte is found and named (Priority: P1)

Anyone checking a bundle later runs `evidence.py verify <bundle>` and learns whether every file still matches its
recorded hash, and which file does not.

**Why this priority**: the reason to hash.

**Independent Test**: `governance.r6_bundle_verify` alters one byte of a content file inside a bundle, removes one,
adds one, and alters the manifest's content root.

**Acceptance Scenarios**:

1. **Given** an untouched bundle, **When** `verify` runs, **Then** it exits 0 with outcome `verified`.
2. **Given** a run folder in which one content byte changed, **When** it is bundled again, **Then** the content root
   differs from the first bundle's.
3. **Given** a bundle in which one content file's byte changed, one file was removed or one unlisted file was added,
   **When** `verify` runs, **Then** it exits 0 with outcome `bundle_mismatch` and names that file.
4. **Given** a bundle whose recorded content root was edited, **When** `verify` runs, **Then** the outcome is
   `bundle_mismatch` naming `content_root`.
5. **Given** a missing path, a file that is not a zip, or a zip without `bundle-manifest.json`, **When** `verify`
   runs, **Then** it exits 3, 3 and 5 with one diagnostic line.

---

### User Story 3 - Volatile values stay out of the content part (Priority: P1)

The paper cites the content root, so nothing that changes with time, host, folder or binary build may be in it.

**Why this priority**: one leaked timestamp makes every content root unique.

**Independent Test**: `governance.r6_bundle_volatile_split` scans every content file of a planted run's bundle for the
listed volatile key names, ISO timestamps and absolute paths, and checks the environment part holds them.

**Acceptance Scenarios**:

1. **Given** a bundle of a planted run, **When** its content part is scanned, **Then** no volatile key name, no ISO
   8601 timestamp and no absolute path appears.
2. **Given** the same bundle, **When** the environment part is read, **Then** it holds the run log, the raw manifests
   with their start and end UTC and `environment.json` with the host name.
3. **Given** a run-folder file with a volatile key nested inside a list, **When** it is bundled, **Then** the key is
   absent from its content copy and present in its raw environment copy.

### Edge Cases

- A run folder with an earlier `bundle.zip`, `bundle-manifest.json` or a left-over atomic-write temporary file: these
  are never bundle input.
- A file that is not valid UTF-8 is bundled as binary (bytes unchanged).
- A JSON file that does not parse is bundled as text (canonical text rules), never dropped.
- An empty run folder or a path that is not a folder: exit 3.
- Non-ASCII file names: stored as UTF-8 names (zip flag 0x800), sorted by their UTF-8 bytes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `evidence.py bundle <run-dir> [--out FILE]` MUST write a deterministic zip and `bundle-manifest.json`
  from the run folder; `run-all` MUST build the same bundle as its last step.
- **FR-002**: The bundle MUST split every file into the content part (canonical form, volatile values removed) and the
  environment part (whole-file environment files, raw copies of files whose canonical form differs, `environment.json`).
- **FR-003**: Canonical form MUST be UTF-8 with LF line endings; JSON with sorted keys, two-space indent and floats
  rounded to 12 significant digits; files in sorted path order.
- **FR-004**: The zip MUST use the fixed timestamp 1980-01-01 00:00:00, permissions 0644, stored entries and sorted
  entry order, so two bundles of the same run folder are byte-identical.
- **FR-005**: `bundle-manifest.json` MUST list every file with part, size and sha256, the content root (sha256 of the
  canonical content manifest) and the environment root, recorded separately.
- **FR-006**: `evidence.py verify <bundle>` MUST check the zip alone (no run folder needed), recompute every file hash and both roots and report `verified` or
  `bundle_mismatch` naming each mismatching, missing or unlisted file and each mismatching root.
- **FR-007**: No volatile key name (contracts/bundle.md), ISO 8601 timestamp or absolute path MAY appear in the
  content part.
- **FR-008**: Exit codes MUST be the R6-061 classes only: 0 (verdict in `outcome`: `bundled` for `bundle`, `verified` or
  `bundle_mismatch` for `verify`), 2 usage, 3 io (run folder missing, not a folder or empty; bundle missing or not a
  zip), 5 validation (no valid `bundle-manifest.json`).
- **FR-009**: The bundle and its manifest MUST be written atomically (temporary file, flush, rename) and MUST hold no
  credential and no prompt or reply text beyond what the run folder holds; bundling is offline, 0 USD, and changes no
  run-folder file.

### Key Entities

- **Bundle manifest**: schema, run id, files (path, part, size, sha256), content root, environment root.
- **Environment record** (`environment/environment.json`): host name, Python version, the list of files moved whole
  and the files whose raw copy is kept.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 bundles of the same run folder are byte-identical; 2 runs in different folders give equal content
  roots.
- **SC-002**: 100% of planted single-file alterations (changed byte, removed file, added file, edited root) are named
  by `verify`.
- **SC-003**: 0 volatile key names, ISO timestamps and absolute paths in the content part of a planted run's bundle.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_bundle_canonical|governance\.r6_bundle_verify|governance\.r6_bundle_volatile_split)"` passes.

## Assumptions

- Development runs (`--dev-bin`) produce the same content as runs of record for the bundle's purpose; the content root
  of record comes from the frozen-build run after MG-769.
- The studio envelope hash and the raw-manifest hash in the summary differ between identical runs (observed: the raw
  studio output and the manifest's end time vary), so both are volatile keys.
