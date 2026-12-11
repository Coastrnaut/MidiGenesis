# Feature Specification: Docs CI job

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1173-mg-1173-docs-ci-job`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1173 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 0; research table DV-03; predecessors MG-1171 and
MG-1172). Scope as drafted: "Separate docs CI: warnings as errors, needs checks, offline link check, input allowlist,
negative independence test (no product build/test reads manual/), performance budget". Acceptance as drafted: "docs job
green; planted product-side read of manual/ fails; no CMake target or gate step references docs". Sources:
`docs/lab/engineering/backlog.md` DV-03 note 3 (no product build or gate step; the docs job never builds the product,
invokes CTest, calls a provider, reads live run trees or writes the ledger; the required build checks offline internal
references and the network link audit is a separate job; proposed budgets cold HTML at most 120 s for 2,000 needs and
300 s for 10,000, warm edit at most 30 s, peak memory at most 2 GiB, measured and not assumed); steer.md 11.8.3
"Artifact-only test and build contract" and performance paragraph (read at 3294afcef); CLAUDE.md docs Python exception
and parking amendment; Round 8 amendment 002.

**Core rule**: the docs CI job is separate from the product CI jobs. It never builds the product, runs CTest, calls a
provider, reads live run trees or writes ledger status, and no product job, CMake target, test preset or gate step
depends on it or reads `manual/`.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where does the docs job live and when does it run? → A: In its own workflow file `.github/workflows/docs-ci.yml`
  on a Linux runner, on pushes and pull requests that touch `manual/**`, `specs/**`, the two ledgers, or any file on the
  independence scan list (FR-006), plus a manual start. Its build step runs with a search path that holds only the docs
  environment and basic system tools and first confirms that no C++ compiler is found. The product workflows add
  `manual/**` to their existing list of ignored paths, so a manual-only change starts no product job.
- Q: Which program runs the independence check, and how does it decide that a product file "refers to" the manual? →
  A: A read-only `independence` step of the MG-1172 docs command (`python -I manual/_env/docs.py independence`). It
  reads the files on a plain scan list (`manual/_env/independence-scan.txt`: every `CMakeLists.txt` and `*.cmake`,
  `CMakePresets.json`, the three product workflows, `cmake/gate.cmake`, and everything under `src/`, `tools/` and
  `tests/`). It splits each line into pieces at spaces, quotes, brackets, commas, semicolons and equals signs, and
  fails on a piece that starts with `manual/` or `manual\`, or contains `}/manual/`, `_env/docs.py` or `docs-ci` (the
  plain rules of `manual/_env/independence-words.txt`). The only allowed mentions are the product workflows' ignored-path line
  for `manual/**`, each named with its file and reason in `manual/_env/independence-allowed.txt`. No regular
  expressions.
- Q: What is on the input allowlist? → A: The plain list `manual/_env/inputs.txt`: `manual/`, `specs/` (read in place),
  `.autonomy/ledger.json` and `docs/lab/paper/ledger.json` (read-only), and `build/docs-inputs/` (approved artifacts
  copied there by MG-1174). Always refused, even if listed: `out/`, `.claude/`, any path holding `holdout`, and
  credential files.
- Q: How are the budgets measured without slowing every run? → A: Every run measures the real manual. A synthetic
  2,000-record fixture, generated into `build/` by the docs command's `synth` step, is measured on every run of the
  default branch and on manual start; the 10,000-record measure runs on manual start only. Over budget never fails the
  job; it writes "over budget, review" in the job summary and the run log.
- Q: Is the docs job a required check, and can it block product work? → A: It is required only for changes that touch
  documentation files (`manual/**`); product jobs, gates and merges of product-only changes never wait on it, and the
  gate never reads its result.

## User Scenarios & Testing *(mandatory)*

The users are documentation authors who push documentation changes, the engineering lead who keeps product CI and gates
independent of documentation, and the owner who wants the manual to stay correct without slowing product delivery.

### User Story 1 - A documentation change is checked on its own (Priority: P1)

When a change touches the manual, the docs job builds it with the locked docs environment (MG-1172), treats every
warning as an error, runs the metamodel rule check (MG-1171) and checks every internal reference offline. The job is
green only when all of these pass.

**Why this priority**: The drafted acceptance; broken records or references must be caught before they reach main.

**Independent Test**: push a manual change with one broken internal reference; the job fails naming it; fix it; the job
is green.

**Acceptance Scenarios**:

1. **Given** a clean manual, **When** the docs job runs, **Then** it is green with 0 warnings and 0 rule findings.
2. **Given** a manual page with a broken internal reference, **When** the docs job runs, **Then** it fails naming the
   page and the reference.
3. **Given** a record that breaks the metamodel (for example a missing mandatory field), **When** the docs job runs,
   **Then** it fails naming the record and the rule.
4. **Given** any build warning, **When** the docs job runs, **Then** it fails (warnings are errors).

---

### User Story 2 - The product never depends on the manual (Priority: P1)

An independence check scans the product side (CMake files, presets, product CI workflows, the gate script, product
sources and tests) and fails when any of them reads, names or depends on `manual/` or the docs environment, or when a
CMake target, build step, test-preset step or gate step refers to documentation.

**Why this priority**: The drafted acceptance; CLAUDE.md requires that no product build, test or runtime reads
`manual/` and that documentation is never a build, test-preset or gate step.

**Independent Test**: run the independence check on a planted product tree whose build file reads a file under
`manual/`; it fails naming the file and line; the real tree passes.

**Acceptance Scenarios**:

1. **Given** a planted product build file that reads a file under `manual/`, **When** the independence check runs,
   **Then** it fails naming the planted file and the line.
2. **Given** a planted gate step or test preset that runs the docs command, **When** the check runs, **Then** it fails.
3. **Given** the real repository, **When** the check runs, **Then** it passes with 0 findings.

---

### User Story 3 - Only allowed inputs are read (Priority: P2)

The docs job reads only an allowlist of inputs (the manual, the `specs/` folders read in place, the ledgers read-only,
approved test and manifest artifacts) and fails when the build tries to include a file outside the allowlist.

**Why this priority**: Keeps private or live data (holdout, run folders, credentials) out of the manual.

**Independent Test**: plant a manual page that includes a file outside the allowlist; the job fails naming it.

**Acceptance Scenarios**:

1. **Given** a planted page that includes a file under `out/`, **When** the docs job runs, **Then** it fails naming
   the page and the path.
2. **Given** only allowlisted inputs, **When** the docs job runs, **Then** the input check passes.

---

### User Story 4 - The build time and memory are measured against a budget (Priority: P3)

Each docs job run records the cold build time, the warm (one-page edit) build time and the peak memory, with the number
of records, and compares them with the budget. A run over budget is flagged for review, not silently passed and not
silently failed.

**Why this priority**: The budgets are proposals to be measured, not assumed; they guide whether the manual stays fast.

**Independent Test**: run the job on the real manual and on a synthetic 2,000-record fixture; the job's summary shows
the three measures and the budget verdict.

**Acceptance Scenarios**:

1. **Given** a synthetic fixture of 2,000 records, **When** the job runs, **Then** its summary shows the cold time, warm
   time and peak memory with "within budget" or "over budget, review".
2. **Given** a run over budget, **When** the job ends, **Then** the summary says "over budget, review" and the lead is
   asked to review it.

### Edge Cases

- A change that touches no documentation file: the docs job does not need to run; the product jobs are unaffected
  either way.
- A change that touches only product files: the docs job still runs its independence check when a product build file,
  preset, product workflow or the gate script changes.
- Lookalike words in product files are not findings: a comment such as `named/manual/bad` (a piece that does not
  start with `manual/`) or a file name such as `check_claims_docs.py` (no `_env/docs.py`) passes; both occur in the
  tree today.
- The network link audit (external links) runs as a separate, non-required job and never blocks the required docs job;
  when it fails or the network is down, the required job's result is unchanged.
- The job never reruns or schedules product CI and never downloads product build artifacts except approved test and
  manifest artifacts named by an exact run (MG-1174).
- The job never reads `out/r6-holdout`, run folders or credentials, and never writes the ledgers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: There MUST be one docs CI job, separate from the Windows, Linux and macOS product jobs, that uses only the
  locked docs environment and docs command of MG-1172, and runs its checks in this order: lock check, no-compiler
  check, build, metamodel rules, internal references, inputs, independence, measures, then the planted fixtures.
- **FR-002**: The docs job MUST build the manual with warnings treated as errors and fail on any warning.
- **FR-003**: The docs job MUST run the MG-1171 metamodel rule check and fail on any finding.
- **FR-004**: The docs job MUST check every internal reference (page, record id, anchor) offline and fail on any broken
  one; external links are checked only by a separate, non-required link audit job.
- **FR-005**: The docs job MUST read only the inputs on `manual/_env/inputs.txt` and fail naming any page that includes a
  path outside it, or any path under `out/` or `.claude/`, holding `holdout`, or holding credentials, even when listed.
- **FR-006**: An independence check (`docs.py independence`, plain word list, no regular expressions) MUST fail when any product build file, preset, product CI workflow, gate script,
  product source or product test reads, names or depends on `manual/` or the docs environment, or when any CMake target,
  build step, test-preset step or gate step refers to documentation. The only exceptions are the allowed mentions named
  with file and reason in `manual/_env/independence-allowed.txt` (the product workflows' ignored-path line).
- **FR-007**: The feature MUST ship 5 planted fixtures, each failing its own check: a product build file reading
  `manual/` (independence), a gate step running the docs command (independence), a page including a path outside the
  allowlist (inputs), a broken internal reference (references) and a metamodel break (rules).
- **FR-008**: Every docs job run MUST record the cold build time, warm build time, peak memory and record count and
  compare them with the budget (cold at most 120 s for 2,000 records and 300 s for 10,000, warm at most 30 s, peak at
  most 2 GiB); over budget MUST be reported as "over budget, review" for the lead, not hidden, and MUST NOT fail the
  job.
- **FR-009**: The docs job's build step MUST run with outbound network blocked (the MG-1172 SC-001 proof). The docs
  job MUST NOT build the product, run CTest, call a provider, read live run trees, read
  `out/r6-holdout`, write the ledgers or schedule or rerun product CI.
- **FR-010**: Product CI jobs and the gate MUST NOT require, wait for or read anything from the docs job; the docs job
  is a required check only for changes that touch `manual/**`.
- **FR-011**: Every failure MUST name the file (and line or record id where one applies) and the broken rule in plain
  words.

### Key Entities

- **Docs job run**: commit, result, warnings, rule findings, reference findings, input findings, independence findings,
  measures.
- **Input allowlist**: the paths the docs build may read.
- **Independence finding**: product file, line, what it refers to (manual, docs environment, docs command).
- **Budget measure**: record count, cold time, warm time, peak memory, verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The docs job is green on the delivery commit with 0 warnings, 0 rule findings, 0 broken internal references
  and 0 input findings.
- **SC-002**: Each of the 5 planted fixtures of FR-007 fails its check, naming the planted file.
- **SC-003**: The independence check (`docs.py independence`) finds 0 product files, targets, presets or gate steps
  that refer to `manual/`, the docs environment or documentation.
- **SC-004**: Every docs job run reports the 3 measures and a budget verdict for the real manual; default-branch runs
  also report them for the 2,000-record fixture, and the first such measurement is recorded in the feature's evidence.
- **SC-005**: The product workflows' job and step lists are unchanged by this feature: comparing them before and after,
  the only difference is the one ignored-path line for `manual/**` in each.

## Assumptions

- The feature is parked: it starts only after rc.2 and the owner's unpark.
- MG-1171 (metamodel and rule check) and MG-1172 (locked environment and docs command) are in place first.
- The budgets are the proposed thresholds of steer.md 11.8.3, to be reviewed, not falsified, if exceeded.
- MG-1174 and MG-1175 add their adapters to the same docs job later; they do not change its separation rules.
