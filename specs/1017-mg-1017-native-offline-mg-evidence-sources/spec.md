# Feature Specification: Native offline `mg_evidence sources check` (MG-1017, F36)

**Feature Branch**: `round8/mg-1015-1017-crosswalk` (group G4; spec folder `specs/1017-mg-1017-native-offline-mg-evidence-sources`)

**Created**: 2026-12-09

**Status**: Draft (implement waits for MG-1013)

**Input**: User description: "MG-1017 (Round 8, handle F36, group G4): native offline `mg_evidence sources check`, a
C++ port of the useful offline citation/source checks of scripts/experiments/citations.py (keys, recount, cache
hashes) plus claim mapping, a deterministic per-reason table with denominators that include failures, a
privacy-safe public summary, and a caller/disposition record. Acceptance R8F36-AC01..AC06. Additive: citations.py
and its tests stay until X06; the counting rule becomes data. Offline, planted-root tests only. Dependency MG-1013."

Plan entry: `docs/lab/engineering/rounds/round8/round8-plan.md` MG-1017 (dependency MG-1013, the research-tools
build option; files: new native sources under tools/evidence, planted-root tests; shared files S9). Master plan:
R8F36 and R8F36-AC01..AC06 (`round8-master-plan.md` section 6). Planning note: branch round8/plan-f27-f06
(1d5843af1), `planning/F36-offline-citation-source-checks.md`, folded in here.

## Background

The paper's citation integrity check (MG-663) is a 493-line Python script that loads the paper's counting rule by
running code from a research-owned tool file. Round 8 keeps only the useful offline checks, as native code reading
structured files, with the rule as data. Research decides which docs/lab tools retire; this feature gives them the
native check and the caller record they need. Nothing changes for the runs of record: the Python check and its four
governance tests stay until X06, when the equivalence evidence of this feature allows its deletion.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every cited reference resolves, or the check names it (Priority: P1)

A research reviewer runs `mg_evidence sources check` on a paper folder. Every DOI, arXiv id and citation key in the
manuscript is matched to the bibliography and the source register. Each unresolved reference is reported with its
kind, its normalized id, the manuscript lines and a status (`missing`, `bib-gap`, `register-gap`); no network is
used.

**Why this priority**: R8F36-AC01; the core of the retained check.

**Independent Test**: CTest `evidence.r8_sources_keys` on planted paper roots.

**Acceptance Scenarios**:

1. **Given** a planted paper root whose manuscript cites one key absent from the bibliography, **When** the check
   runs, **Then** the result names that key with status `missing` and its line, the keys check status is `fail` and
   the exit code is 0 (the check ran).
2. **Given** a DOI present in the register but not in the bibliography, **When** the check runs, **Then** it is
   `bib-gap` unless the register marks the work as a compared system or a contrary/partial use (`exempt`, with the
   reason).
3. **Given** an arXiv DOI (10.48550/arXiv.*) in one file and the bare arXiv id in the other, **When** the check runs,
   **Then** they resolve to each other.
4. **Given** any run, **When** the check runs, **Then** no network connection is attempted and no network library is
   linked into the program.

---

### User Story 2 - The counted-link table is recomputed from data, failures included (Priority: P1)

The reviewer needs the counted links per reason recomputed from the literature files and compared with the
register's recorded summary. The counting rule is a small data file, not code loaded from a research tool. The
table lists every verdict class (counted, partial, rejected, not_counted, unreviewed, contrary), so a failed or
unreviewed link is never hidden from the denominator.

**Why this priority**: R8F36-AC02 and the recount half of MG-663.

**Independent Test**: CTest `evidence.r8_sources_recount` on a hand dataset with a golden table.

**Acceptance Scenarios**:

1. **Given** a hand literature folder with 2 claims, 3 reasons and 9 links (counted, partial, rejected, unreviewed,
   a duplicate work key, a link without full-text access and one contrary entry), **When** the check runs, **Then**
   the per-reason counts, the verdict counts and the totals equal the hand-written golden table, and
   `links_total` (the denominator) includes every link.
2. **Given** the same folder run twice, **When** the outputs are compared, **Then** they are byte-identical.
3. **Given** a register summary that differs from the recount in one field, **When** the check runs, **Then** the
   difference is listed with recorded and recomputed values and the recount status is `fail`.
4. **Given** review files `review-round2.json` and `review-round10.json` for the same link, **When** the check
   runs, **Then** round 10 overrides round 2 (numeric round order).

---

### User Story 3 - Claims map to their evidence and limits (Priority: P2)

A reviewer checks that each claim's reasons point to source records that exist, at the recorded version, and that a
claim with a stated limitation keeps it. A reason whose linked work is not in the register is flagged by name.

**Why this priority**: R8F36-AC03.

**Independent Test**: CTest `evidence.r8_sources_claims`.

**Acceptance Scenarios**:

1. **Given** a planted claim file whose reason links a work key absent from the register, **When** the check runs,
   **Then** the claim map names the claim, reason and work key as `missing-source`.
2. **Given** a link with a revision of 3 or more and no source URL or cache hash, **When** the check runs, **Then**
   it is reported as provenance-ungated and not counted in the provenance-gated total.
3. **Given** a claim with a `limitation` field, **When** the check runs, **Then** the claim map carries it unchanged;
   a claim without one is listed as `no-limitation-stated` (information, not a failure).

---

### User Story 4 - A public summary never leaks private locators (Priority: P2)

The reviewer shares the check's summary. The public view never contains absolute local paths, MidiGenesis-out
locators, user names from paths or anything shaped like a key or token; a planted secret in an input is replaced by
a fixed redaction mark and counted.

**Why this priority**: R8F36-AC05.

**Independent Test**: CTest `evidence.r8_sources_privacy`.

**Acceptance Scenarios**:

1. **Given** a planted register whose notes contain an absolute local path, a `MidiGenesis-out` locator and a string
   shaped like an API key, **When** the check writes `--public`, **Then** none of the three appear in any output
   byte, each is replaced by `[redacted]`, and the summary counts 3 redactions.
2. **Given** the default (non-public) output, **When** the check runs, **Then** paths are shown relative to the
   paper folder, never absolute.

---

### User Story 5 - The native check agrees with the historical one (Priority: P2)

Before citations.py can retire at X06, the native check must give the same finding set (by kind, id and status for
keys, by field for recount differences, by work key and status for the cache) and the same exit class as
citations.py on the same planted roots. The historical golden report is not edited; a difference is reported as a
method mismatch.

**Why this priority**: R8F36-AC06.

**Independent Test**: CTest `evidence.r8_sources_equivalence` (runs citations.py with `python -I` on planted roots
only, dev inputs).

**Acceptance Scenarios**:

1. **Given** the MG-663 fixture root tests/r6/paper/citations/fixtures/paper and 4 variants planted from it in a
   scratch copy (one missing key, one duplicate link, one cached file with a changed byte, no cache folder), **When**
   both checks run on each of the 5 roots, **Then** their finding sets and exit classes are equal.
2. **Given** a planted rule data file with version 2 (one countable condition changed), **When** the comparison
   runs, **Then** the finding sets differ and the test reports `method-mismatch` naming rule version 2 against the
   oracle's integrate.py rule, and the historical golden report is only read, never changed.

---

### User Story 6 - Each candidate script has a traced caller and a disposition (Priority: P3)

A reviewer reads one record listing citations.py and the docs/lab/paper tools this check could replace, each with
its callers found in the repository (file and line), its purpose and a proposed disposition (`port` when it has an
active caller, `retire` when it has none, `research-decides` otherwise). No disposition converts a script into a
port quota.

**Why this priority**: R8F36-AC04; research owns the final decision.

**Independent Test**: CTest `evidence.r8_sources_dispositions` (the record's callers exist at the named lines).

**Acceptance Scenarios**:

1. **Given** the record, **When** the test runs, **Then** every named caller file exists and contains the named
   script name at or near the named line.
2. **Given** a planted record row whose caller does not exist, **When** the test runs, **Then** it fails naming the
   row.

### Edge Cases

- No cache folder: cache status `absent`, never a failure, never a download.
- A cache file path that leaves the cache folder (`..`, absolute, drive letter): treated as `file absent`.
- Malformed JSON, non-UTF-8 input or a missing required input file: exit 4 (parse) or 3 (io) naming the file
  relative to the paper folder.
- An output folder inside the paper folder: refused with exit 2 (the paper folder is read-only).
- Empty manuscript: keys check passes with 0 identifiers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence sources check --paper-dir DIR [--pdf-dir DIR]... [--rule FILE] [--out-dir DIR]
  [--public] [--json]` MUST run the keys, recount, cache and claims checks offline and read-only, with exit codes 0
  (ran; verdict in the result), 1 internal, 2 usage, 3 io, 4 parse, matching citations.py.
- **FR-002**: Keys MUST follow citations.py's identifier rules: DOI, arXiv and `[@key]`/`\cite{}` extraction per
  manuscript line, the same normalization, arXiv-DOI cross-resolution and the statuses `ok`, `missing`, `bib-gap`,
  `register-gap`, `exempt`.
- **FR-003**: The counting rule (countable review, key normalization, review order) MUST be read from the versioned
  data file `tools/evidence/sources/rule-v1.json` embedded at build time (default) or given by `--rule`; it MUST NOT execute code from the paper folder.
- **FR-004**: The recount MUST produce per-reason counts, verdict counts, `links_total`, `contrary_entries`,
  `counted_links`, provenance-gated count, orphan reviews and differences against the register and SOURCES.md, with
  every link in `links_total`.
- **FR-005**: The cache check MUST hash recorded cache files when a cache folder exists and report `absent` when
  none does; it MUST never fetch anything.
- **FR-006**: The claims map MUST list, per claim and reason, each linked work key with status `ok`,
  `missing-source` or `provenance-ungated`, and the claim's limitation text or `no-limitation-stated`.
- **FR-007**: `--public` MUST redact absolute paths, `MidiGenesis-out` locators and key/token-shaped strings
  (the patterns of the Clarifications); the sha256 exemption applies only to a
  value of exactly 64 lowercase hex characters in a field whose name contains `sha256`, so a secret is never
  exempted by its field name alone from every output, replacing each with `[redacted]` and counting them.
- **FR-008**: Output MUST be deterministic: sorted keys and rows, no timestamps in the compared part, paths relative
  to the paper folder.
- **FR-009**: The program MUST NOT link a network library; `evidence.r8_sources_no_network` fails if one is in
  the link closure of mg_evidence (with none linked, no connection can be attempted at run time), and the
  configure-time Qt/network guard of mg_evidence stays in place.
- **FR-010**: The feature MUST add an equivalence test against citations.py on planted roots (FR-001..FR-005 scope)
  and a method-mismatch report when rule versions differ; historical golden files are not edited.
- **FR-011**: The feature MUST add a caller/disposition record (`tests/evidence/sources/dispositions.tsv`) for citations.py and the docs/lab/paper tools named
  in the planning note, with a test that each named caller exists.
- **FR-012**: citations.py, its tests and `release.cpp`'s use of it MUST stay unchanged (deletion is X06 work after
  this proof); no file under docs/lab/paper is changed, and the only one read is `docs/lab/paper/tools/integrate.py`, passed
  read-only to citations.py as the equivalence oracle's rule (as the MG-663 tests already do; its sha256 is taken
  before and after the test); nothing under out/ or the holdout is read.
- **FR-013**: The command MUST be built only when the research-tools build option of MG-1013 is ON (default per
  MG-1013), Qt-free, C++ and CMake only.

### Key Entities

- **Identifier finding**: kind, normalized id, manuscript lines, status, exemption reason.
- **Rule data**: version, countable conditions, key normalization, review order.
- **Recount table**: per-reason counts, verdict counts, totals, differences.
- **Claim map row**: claim, reason, work key, status, limitation.
- **Disposition row**: script, purpose, callers (file:line), disposition, owner.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The native finding set equals citations.py's on 5 of 5 roots (the MG-663 fixture and 4 planted
  variants), with equal exit classes.
- **SC-002**: The hand dataset's table equals its golden in all fields over 2 runs (byte-identical).
- **SC-003**: 3 of 3 planted private strings are absent from the public output and counted.
- **SC-004**: 0 network libraries linked and 0 connection attempts in every test.
- **SC-005**: Every disposition row's callers verified (100%); 1 planted wrong caller detected.
- **SC-006**: 0 changes to citations.py, its tests, docs/lab/paper, out/ or registration files.

## Assumptions

- The two remaining research documents after F43 are the manuscript and its source register (planning note Q1
  default); research confirms.
- Cache hashes stay, report-only (Q2 default).
- sources.json stays data edited by research; its regeneration retires with the network path (Q3 default).
- MG-1013 provides the research-tools build option; until it is merged into this branch, implementation waits
  (brief rule).
- Equivalence runs citations.py with `python -I` on planted roots only (dev inputs; Python stays as the oracle
  until X06).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (lead decision, recorded here).

- Q: Where does the counting-rule data live and how does the command find it without a source tree? → A: one JSON
  file `tools/evidence/sources/rule-v1.json` (schema `mg.r8.sources_rule/1`, `version` 1), embedded into the program
  at build time; `--rule FILE` replaces it for a run, and the result names the rule version used.
- Q: What does the command write? → A: the `mg_evidence` JSON envelope on stdout with `--json` (schema
  `mg.r8.sources_check/1`); with `--out-dir` it also writes `sources-check.json` and `sources-check.md` there, never
  inside the paper folder.
- Q: Which strings does `--public` redact? → A: absolute paths (a drive letter followed by `:\` or `:/`, or a path
  starting with `/home/`, `/Users/`, `/root/`), any text containing `MidiGenesis-out`, `sk-` followed by 20 or more
  of `[A-Za-z0-9_-]`, values after `api_key=`, `token=` or `secret=`, and any run of 40 or more hex or base64
  characters that is not a sha256 field value of an input record (those are hashes, kept).
- Q: Which planted roots do the tests use? → A: the existing MG-663 fixtures under tests/r6/paper/citations/fixtures
  (read-only, for the equivalence test) and new hand fixtures under `tests/evidence/sources/fixtures/` for the
  recount golden, claims, privacy and disposition tests; nothing under docs/lab/paper.
- Q: Where is the caller/disposition record kept? → A: `tests/evidence/sources/dispositions.tsv` (columns script,
  purpose, callers, disposition, owner, notes), checked by its test; research may edit the disposition column as data.
