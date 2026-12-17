# Feature Specification: Consolidate core validation and the review package (F11)

**Feature**: MG-3618 (MGChart programme row F11, owner decision 115) · **Created**: 2026-12-16 · **Status**: Draft
**Input**: Move shared chart validation into Qt-free C++20, keep the 17 MG-3605 review modules in one repository-local
Python package under `scripts/experiments/` (decision 109), inventory them and correct the conflicting Python location
guidance. Each extraction rolls back on its own.

## Baseline and divergences

- The 17 modules already moved to `scripts/experiments/review/` (branch fix/ci-27f). Before any extraction the
  entry-point fault pack `core.experiment_entry_points` recorded 45 rows (exit status, JSON output, last error line,
  library names) from a clean copy of the package (commit d78e9ba20). That pack is this item's F03 baseline: no F03
  fault pack exists in the private evidence folder. Divergence D1.
- No thin shims at the old `scripts/*.py` paths: `governance.r6_no_python_tooling` refuses Python outside the allowed
  places and must pass unchanged (ledger acceptance). The old paths are gone; the guides name the new ones. Divergence D2.
- `review_queue.py` and `chart_review.py` already share `review_evidence`'s `require` and `fingerprint` (457a298ad).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One native authority for patch profiles (Priority: P1)

An engineer reviewing a chart edit with `--patch-check PROFILE.json` (or a plan's `profiles`) gets the profile
checked by the native command line, so the studio, the CLI and the review package share one implementation.

**Independent Test**: run `midigenesis chart-patch-profile` on valid and invalid synthetic profiles and compare exit
codes, reasons and the SHA-256.

**Acceptance Scenarios**:

1. **Given** a valid profile for dialect `funk` and lane `BASS`, **When** the command runs with `--dialect funk --lane
   BASS`, **Then** it exits 0 and prints one JSON line `{"ok":true,"sha256":"<sha256 of the file bytes>"}`.
2. **Given** a profile with any one of the refused shapes listed in FR-003, **When** the command runs, **Then** it
   exits 5 and prints `error: <reason>` with the same reason text the Python check used.
3. **Given** a missing file or a wrong number of arguments, **When** the command runs, **Then** it exits 3 (I/O) or 2
   (usage).

### User Story 2 - The review package keeps its behaviour (Priority: P1)

**Independent Test**: `core.experiment_entry_points` and the existing chart review patch checks.

**Acceptance Scenarios**:

1. **Given** the package after the extraction, **When** the fault pack runs, **Then** all 45 rows equal the recorded
   baseline.
2. **Given** `chart_review.py --patch-check` with a blocking, a quiet-band, an overlapping and a wrong-lane profile,
   **When** it runs, **Then** the statuses and refusal texts are those of the Python check (chart_review_test).

### User Story 3 - A reader can find every module (Priority: P2)

**Acceptance Scenarios**:

1. **Given** `scripts/experiments/README.md`, **When** a reader looks up any of the 17 modules, **Then** it states
   its entry kind (command, stdio server, library), whether the optional `mg_offline_experiment` target copies it,
   its helper imports and optional dependencies.
2. **Given** `scripts/README.md`, **When** a reader asks where Python may live, **Then** it names
   `scripts/experiments/` (including the `review/` package) and no longer says the folder holds only five modules.

### Edge Cases

- Duplicate key anywhere in the profile: `duplicate JSON field`.
- A file that is not JSON, or uses NaN or Infinity literals: `invalid patch profile JSON` (Python gave its decoder's
  message or a measurement error; decoder text is not a contract). Divergence D3.
- `calibration` without `gain_db`: `missing or invalid measurement` (Python raised a KeyError). Divergence D4.
- The file changes between the native check and the Python read: `patch profile changed during validation`.
- Empty or larger than 16384 bytes: `empty or oversized input`.

- `review_evidence.Journal` is renamed `MeasurementCache`: it writes one file per key with exclusive create and appends
  nothing, so no journal-append command was needed. Divergence D5.
- The core SHA-256 is about 14 times slower than Python's OpenSSL on large files (20 MB in about 240 ms), so each
  chart_review run spends about 0.3 s more hashing the two binaries; the 1.5-second budget case of chart_review_test
  failed once under load and passed on rerun. Follow-up: a faster core SHA-256. Divergence D6.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Qt-free core MUST provide the patch-profile check as a library function taking the file bytes,
  dialect and lane, returning the SHA-256 of the bytes or a refusal reason.
- **FR-002**: The command line MUST expose it as `midigenesis chart-patch-profile PROFILE.json --dialect D --lane L`
  (legacy file command; exit 0 ok, 2 usage, 3 I/O, 5 refusal).
- **FR-003**: The refusals, checked in this order, MUST be: `empty or oversized input`; `duplicate JSON field`;
  `invalid patch profile JSON`; `invalid patch profile` (not an object or an unknown field); `patch profile does not
  match dialect and edited lane`; `missing patch name`; `invalid patch key list`; `empty allowed_keys`; `invalid patch
  calibration`; `missing or invalid measurement`; `invalid response profile`; `probes need floor_db`; `use calibrated
  responses or velocity bands`; `invalid probe`; `invalid probe fields`; `invalid probe interval`; `invalid velocity
  band`; `invalid key or velocity`; `overlapping velocity bands`; `empty patch profile`; `conflicting patch keys`. The
  rules for each are those of `patch_profile` in chart_review.py at 457a298ad.
- **FR-004**: `chart_review.patch_profile` MUST call the command (from `--bin-dir`), raise the reason unchanged on
  exit 5, keep its returned profile echo (parsed in Python, plus `sha256`) and refuse when the SHA-256 it reads differs
  from the command's.
- **FR-005**: The entry-point pack MUST give the recorded 45 rows after the change.
- **FR-006**: The two guides MUST carry the 17-module inventory and the corrected location rule (US3).
- **FR-007**: Each extraction (C++ check, Python call, guides) MUST be a separate commit, revertable alone.
- **FR-009** (lead scope addition, 2026-12-16): the review package's hashing and sorted JSON MUST run in Qt-free C++
  (`mg_evidence review-serve`, one process per Python process), byte-identical to the Python forms they replace, so
  `governance.r7_thin_wrappers` finds 0 sites in `scripts/experiments/review` without editing
  `thin_wrappers_retained.txt`; a missing file still raises FileNotFoundError.
- **FR-008**: The test `cli.chart_patch_profile` MUST cover every FR-003 reason, a valid profile, the SHA-256 and the
  exit codes 2, 3 and 5.

### Key Entities

- **Patch profile**: JSON object with `dialect`, `lane`, `patch` and optional key lists, calibration, velocity bands
  or calibrated responses, `floor_db` and `zero_gain_mutes`.

## Success Criteria *(mandatory)*

- **SC-001**: 21 of 21 refusal reasons and the valid case behave as FR-003 states in the new test.
- **SC-002**: 45 of 45 entry-point rows equal the baseline.
- **SC-003**: Every one of the 17 modules appears once in the inventory.
- **SC-005**: `governance.r7_thin_wrappers` reports 0 sites; 208 objects in 6 sorted forms hash and print
  byte-identically to json.dumps (parity probe).
- **SC-004**: `governance.r6_no_python_tooling` passes unchanged (checked by the final gate).

## Assumptions

- The command is a legacy file command (`legacy:legacy_file` in the studio coverage map); the lead regenerates the
  generated audit and catalogue files on main after the merge (regen rule of 2026-12-07).
- Unicode whitespace in `patch` is treated as ASCII whitespace by the native check; profiles are ASCII in practice.
- Only the patch-profile check moves in this item; further extractions follow the same pattern under later ids.
