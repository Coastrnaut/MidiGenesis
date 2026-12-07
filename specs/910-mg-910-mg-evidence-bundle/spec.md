# Feature Specification: `mg_evidence bundle write/verify/compare` and `mg_evidence lineage write/query/check`

**Feature Branch**: `feat/mg-910-912-evidence-pack` (spec directory `910-mg-910-mg-evidence-bundle`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-910, Round 7 group G2 (mg_evidence pack), amendment `round7pre1206`. Predecessor MG-908 (G1, the
mg_evidence core: tool skeleton, command table, envelope, exit table, Python-compatible JSON writer, file helpers).
Ports of scripts/experiments/evidence.py `bundle` and `verify` (MG-791), the bundle comparison of `cleanroom
--reference --candidate` (MG-795, `compare_bundles` and the compare-mode report) and `lineage write|query|check`
(MG-796). Acceptance rows of docs/lab/paper/v2/equivalence-checklist.md section 5: O6 (bundle write and verify), O7
(the bundle-pair comparison part) and O8 (lineage), on mock or dry-run development and synthetic inputs only (5.1).
The clean-room checkout, build and pipeline run (`cleanroom --commit`) and the release cases of O8 (release
assemble/check) stay with the orchestration group; the O6 `selfcheck` part and its planted outbound connection are
MG-908's (G1). The Python
stays the oracle until the removal features; this feature adds no caller switch.

## Clarifications

### Session 2026-12-07

Autonomous run: each question resolved with the documented default (lead rule "never ask"); nothing asked.

- Q: Where does the `host` value of environment.json come from, and how do the byte-identity tests make both sides
  equal? → A: From the environment variable COMPUTERNAME (Windows) or HOSTNAME (elsewhere), empty string when unset;
  the oracle patches Python's `platform.node` to the same value and `platform.python_version` to return None, so
  both bundles carry the same environment.json and the zip bytes can be compared whole (FR-004).
- Q: Are volatile strings matched on bytes or on characters? → A: On Unicode code points, as Python's `re` on `str`
  does (the `\s` and word-boundary classes with Python's Unicode classes), so a non-ASCII space or letter next to a path or time gives the
  same split as Python (FR-002).
- Q: Which root does `bundle compare` use for its default report folder? → A: `--root DIR`, default the current
  directory (G1 convention for every root option); the default report folder is `<root>/out/cleanroom/compare-report`
  (FR-005).
- Q: What does a command print without `--json`? → A: The result object as evidence.py prints it, byte for byte: the
  pretty form for bundle write and verify, the `ensure_ascii=False` pretty form for compare and lineage (lead decision
  at implement, reversible: byte-identical stdout keeps the later thin wrappers trivial); `--json` gives the G1
  envelope. Equivalence is measured on stdout, exit code and the written files (FR-009).
- Q: What happens with files or archives that would need zip64 (4 GiB or more, or 65535 entries or more)? → A: The
  command refuses with exit 3 `evidence.io.zip64` and writes nothing; development and mock runs stay far below that
  (Python would write zip64 records there; a documented limit, not a silent difference) (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write and verify a deterministic run bundle (Priority: P1)

The evidence pipeline (later `mg_evidence run-all`) and research pack a finished run folder into one deterministic
bundle (a stored zip plus bundle-manifest.json) whose content part is canonical and whose environment part keeps
timings, hosts, paths and raw files apart, and verify any bundle later.

**Why this priority**: every later release, reproduction and lineage step reads the bundle; a byte drift here changes
every content root.

**Independent Test**: On planted run folders (JSON, JSON lines, text with ISO times and absolute paths, binary files,
environment files, non-ASCII names), run `mg_evidence bundle write` and evidence.py `bundle` on two copies; compare
the zip and manifest bytes; run `bundle verify` and evidence.py `verify` on the bundle and on planted damaged copies.

**Acceptance Scenarios**:

1. **Given** a planted run folder, **When** `bundle write RUN` runs, **Then** bundle.zip and bundle-manifest.json are
   byte-identical to evidence.py's from a copy of the same folder (with the two declared environment fields equal,
   FR-004), and the result object equals evidence.py's (outcome `bundled`, run_id, files, content_root,
   environment_root).
2. **Given** that bundle, **When** `bundle verify` runs, **Then** the result equals evidence.py `verify` (outcome
   `verified`, files, content_root, empty mismatches).
3. **Given** planted damaged copies (one changed content byte, one entry removed, one unlisted entry added, a changed
   size, a changed root in the manifest), **When** verify runs, **Then** each gives `bundle_mismatch` with the same
   mismatch list (path and reason) as evidence.py.
4. **Given** a missing folder, an empty folder, a missing bundle, a file that is not a zip, a zip without a valid
   bundle-manifest.json, **When** the commands run, **Then** the exit code (3 or 5) and the error class equal
   evidence.py's.

---

### User Story 2 - Compare two bundles (Priority: P1)

Reproduction and clean-room checks compare the content part of two bundles byte for byte and list environment
differences apart, so that a rerun on the same build can be called identical.

**Independent Test**: On planted bundle pairs, run `mg_evidence bundle compare` and evidence.py `cleanroom
--reference A --candidate B`; compare the report JSON and Markdown bytes.

**Acceptance Scenarios**:

1. **Given** an identical pair, **When** compare runs, **Then** outcome `identical`, as in Python.
2. **Given** a pair differing in one content byte, **When** compare runs, **Then** outcome `content_differs` with the
   same path, kind `bytes` and first differing offset.
3. **Given** a pair differing only in volatile fields, **When** compare runs, **Then** outcome `identical` and the same
   environment differences (path and field names).
4. **Given** a pair where one side has an extra content file or one side is damaged, **When** compare runs, **Then**
   the same `missing_in_reference`/`missing_in_candidate` items, or `invalid_bundle` with the same mismatches.
5. **Given** any of these pairs, **When** compare writes its report, **Then** cleanroom-report.json and
   cleanroom-report.md are byte-identical to evidence.py's compare-mode report.

---

### User Story 3 - Lineage records per table and number (Priority: P2)

Release assembly and research trace every reported table and inline number back through the render, result files,
run activity, frozen entry, fixture set, executables, seeds and studio command lines, all read from the bundle, and
check those chains later.

**Independent Test**: On a planted bundle and table list, run `mg_evidence lineage write|query|check` and evidence.py
`lineage`; compare the record files byte for byte and the check and query results; break links in planted copies.

**Acceptance Scenarios**:

1. **Given** a planted bundle and table list, **When** `lineage write` runs, **Then** every `*.prov.json` record is
   byte-identical to evidence.py's and the result equals Python's (`written`, records).
2. **Given** those records, **When** `lineage check` runs, **Then** outcome `lineage_ok` with the same record count.
3. **Given** planted breaks (a record that is not JSON, an undefined relation endpoint, an unknown section, a render
   without results, a run without an executable, a changed result file in the bundle, changed seeds or command lines),
   **When** check runs, **Then** outcome `lineage_broken` with the same id and reason text per broken record.
4. **Given** a record id, **When** `lineage query` runs, **Then** the chain, completeness and missing link equal
   evidence.py's; an unknown id exits 3 as in Python.
5. **Given** a malformed table list (wrong schema, repeated id, a result file missing from the bundle, a number field
   missing from its result), **When** write runs, **Then** it refuses with the same exit code and message as Python.

### Edge Cases

- Run-folder files that are not UTF-8, JSON files that do not parse, JSON lines with blank lines, CRLF text: the same
  canonical form as Python (raw bytes kept, text canonicalisation, blank lines dropped, CRLF to LF).
- Floats in content JSON rounded to 12 significant digits as Python `float(f"{v:.12g}")`, including integers-valued
  floats (`1.0`) and exponents.
- Volatile strings (ISO times, Windows drive or UNC paths, strings starting with `/` and a letter) dropped from JSON
  values; in text replaced by `<utc>` and `<path>`.
- Non-ASCII file names: UTF-8 byte order of names and the zip UTF-8 name flag as Python's zipfile writes them.
- Files named `bundle.zip`, `bundle-manifest.json` or ending in `.tmp` in the run folder are not bundled.
- A run folder with a file of 4 GiB or more or 65535 entries or more: refused, exit 3 `evidence.io.zip64` (a
  documented limit).
- A lineage folder with no record gives `lineage_broken` with 0 records (Python's rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence bundle write RUN [--out FILE]` MUST write bundle.zip (default `RUN/bundle.zip`) and
  bundle-manifest.json beside it, with the same entries, entry order, canonical content forms, environment part,
  manifest rows, content and environment roots and zip bytes as evidence.py `bundle` (stored entries, fixed date
  1980-01-01, Unix attributes 0644, entries in UTF-8 byte order), written atomically.
- **FR-002**: The content form of each file MUST follow evidence.py `canonical`: binary suffixes and non-UTF-8 files
  raw; `.json` re-dumped without volatile keys and strings, floats to 12 significant digits, sorted keys, indent 2,
  non-ASCII kept; `.jsonl` one compact line per non-blank line; other text with ISO times as `<utc>` and absolute
  paths as `<path>`; a file whose content form differs from its bytes also keeps its raw copy under
  `environment/raw/`; the four environment files go to `environment/raw/` whole.
- **FR-003**: `mg_evidence bundle verify BUNDLE` MUST recompute every listed entry's size and sha256 and both roots
  and report unlisted, missing, size, sha256 and root mismatches in evidence.py's order and wording, outcome
  `verified` or `bundle_mismatch`.
- **FR-004**: environment/environment.json MUST hold the keys `host`, `python`, `raw_kept` and `whole` as in
  evidence.py; `host` is the machine name from COMPUTERNAME or HOSTNAME (empty when unset) and `python` is `null` (no Python runs). These two are
  the declared record-identity fields of this feature (equivalence-checklist 5.3): they and the values derived from
  them (environment_root, the manifest and zip bytes) are the only allowed differences; the byte-identity tests set
  them equal on both sides.
- **FR-005**: `mg_evidence bundle compare --reference A --candidate B [--report-dir DIR] [--root DIR]` MUST verify both bundles,
  compare every entry and return the same report as evidence.py `cleanroom --reference A --candidate B` (mode
  `compare`; outcome `identical`, `content_differs` or `invalid_bundle`; content differences with path, kind and first
  differing offset; environment differences with path and dotted field names), and write cleanroom-report.json and
  cleanroom-report.md (default folder `<root>/out/cleanroom/compare-report`, root default the current directory) byte-identical to
  Python's.
- **FR-006**: `mg_evidence lineage write BUNDLE --tables LIST [--out DIR]` MUST validate the table list as
  evidence.py `table_items` and write one PROV-JSON record per table and number (default folder `lineage/` beside the
  bundle), byte-identical to evidence.py's records, file names as `record_name`.
- **FR-007**: `mg_evidence lineage check BUNDLE [--lineage DIR]` MUST validate structure, walk every chain and compare
  every recorded value with the bundle in evidence.py's order, returning `lineage_ok` or `lineage_broken` with the
  same broken items (id and reason), sorted by id.
  The default lineage folder of check is `lineage/` beside the bundle.
- **FR-008**: `mg_evidence lineage query ID [--lineage DIR]` MUST return the same object as evidence.py
  `lineage_query` (id, complete, missing, chain with each node's attributes and id); default folder `./lineage`.
- **FR-009**: Every command MUST use the mg_evidence envelope and exit table (0 done, 2 usage, 3 io, 5 validation);
  each refusal MUST map to the same exit code as the Python command; result objects have schemas under
  docs/cli/schema/.
- **FR-010**: The commands MUST read and write only the files named on their command line and their stated default
  locations; no network connection, no Qt, no process start.
- **FR-012**: Each written JSON file MUST use the Python form of its call site: bundle-manifest.json and
  environment.json `json.dumps(indent=2, sort_keys=True)` (non-ASCII escaped); canonical `.json` content, lineage
  records and cleanroom-report.json `json.dumps(indent=2, sort_keys=True, ensure_ascii=False)`; `.jsonl` content and
  the root hashes `json.dumps(sort_keys=True, separators=(",", ":"), ensure_ascii=False)`.
- **FR-011**: Equivalence MUST be shown by the CTest `evidence.r7_bundle` (bundle and lineage in one oracle, lead
  decision at implement: the lineage steps read the bundles the bundle steps write) that runs a short
  oracle (`python -I`) importing evidence.py on planted inputs built by the test from D/S/P classes only, and compare
  bytes and canonical JSON with mg_evidence; the oracles go with the Python in the removal features.

### Key Entities

- **Run folder**: the files of one pipeline run (results, manifests, logs, journal).
- **Bundle**: bundle.zip with `content/` (canonical forms), `environment/` (raw copies, environment.json) and
  bundle-manifest.json (rows path, part, size, sha256; content_root; environment_root).
- **Compare report**: the cleanroom report in compare mode (outcome, roots, differences, invalid sides).
- **Table list**: `midigenesis.r6.table_list.v1` with tables (id, results) and numbers (id, result, field).
- **Lineage record**: one PROV-JSON document per table or number (prefix, entity, activity, used, wasGeneratedBy,
  wasDerivedFrom, bundle.r6:record).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted run folder of the test (at least 6 kinds of file content plus a non-ASCII name), the
  bundle zip and manifest bytes are identical to evidence.py's (100%).
- **SC-002**: On every planted damaged bundle (at least 5 kinds) and every planted pair (at least 5 kinds), verify and
  compare results and reports are identical to evidence.py's.
- **SC-003**: On the planted lineage bundle, 100% of records are byte-identical, and every planted break (at least 7
  kinds) gives the same id and reason as evidence.py.
- **SC-004**: `ctest -R "^evidence\.r7_bundle$"` passes, and the full Release suite stays green.
- **SC-005**: No test input comes from a registered input, the holdout or its backup; the multiplicity registry and
  frozen texts are byte-unchanged after the tests.

## Assumptions

- G1 (MG-906..909) is merged before implementation; its writer gains one form for Python
  `json.dumps(indent=2, sort_keys=True, ensure_ascii=False)` if it lacks it.
- The oracle tests run with the repository's Python as G1's oracles do; the Python is the reference, not the product.
- The cleanroom report's `report_dir` and the run id come from the paths given; the tests use the same folder names on
  both sides.
- Volatile-string matching works on Unicode code points as Python's regular expressions do (Clarifications).
