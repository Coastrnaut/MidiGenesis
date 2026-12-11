# Feature Specification: Locked docs environment

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1172-mg-1172-locked-docs-environment`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1172 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 0; research table DV-02; predecessor MG-1171).
Scope as drafted: "Pinned Sphinx, MyST, Sphinx-Needs with wheel hashes and recorded licences; no automatic downloads;
one local docs command (CLAUDE.md Python exception already in place)". Acceptance as drafted: "clean build from
checkout with no C++ compiler; lock check refuses an unpinned or unhashed wheel". Sources:
`docs/lab/engineering/backlog.md` DV-02 note 2; steer.md 11.10 Q1 and Q2 (read at 3294afcef) and its tool-source
paragraph (exact constraints, licence files, wheel hashes and Python version resolved at the lock; direct and transitive
licences recorded; no automatic network downloads in a normal build); CLAUDE.md docs Python exception (owner
2026-12-09) and parking amendment (owner 2026-12-10 18:11 EST); Round 8 amendment 002.

**Core rule**: the docs environment holds only Sphinx configuration and small read-only adapters. It never builds the
product, runs CTest, calls a provider or writes ledger status, and no other Python is added under this exception.

## User Scenarios & Testing *(mandatory)*

The users are documentation authors who build the manual on their own machine, the docs CI job (MG-1173) that builds it
on a runner, and the lead who reviews any change to the pinned tool set.

### User Story 1 - One command builds the manual from a checkout (Priority: P1)

An author with a fresh checkout, the pinned Python version and the local wheel set runs one documented docs command and
gets the HTML manual in the build folder, with no C++ compiler, no CMake configure and no network access.

**Why this priority**: The drafted acceptance; the docs lane must be independent of the product build.

**Independent Test**: on a machine (or runner) without a C++ compiler and with outbound network blocked, run the docs
command on a clean checkout; the HTML manual is produced and nothing is downloaded.

**Acceptance Scenarios**:

1. **Given** a clean checkout, the pinned Python and the locked wheel set, **When** the author runs the docs command,
   **Then** the HTML manual is written under the build folder and the command exits 0.
2. **Given** the same machine with no C++ compiler on the path, **When** the docs command runs, **Then** it still
   succeeds (it never calls a compiler, CMake or CTest).
3. **Given** outbound network blocked, **When** the docs command runs, **Then** it succeeds and makes zero outbound
   connections.
4. **Given** a wheel missing from the local wheel set, **When** the docs command runs, **Then** it stops with a message
   naming the missing wheel and never tries to download it.

---

### User Story 2 - The lock refuses unpinned or unhashed tools (Priority: P1)

The lock check reads the lock file and refuses any entry without an exact version or without a wheel hash, and any
wheel whose bytes do not match its recorded hash.

**Why this priority**: The drafted acceptance; a lock that accepts loose entries is not a lock.

**Independent Test**: run the lock check on three planted lock files (one unpinned entry, one entry without a hash, one
wheel whose bytes differ from its hash); each fails naming the entry; the real lock passes.

**Acceptance Scenarios**:

1. **Given** a planted lock with an entry that names a version range instead of one exact version, **When** the lock
   check runs, **Then** it fails naming the package.
2. **Given** a planted lock with an entry without a wheel hash, **When** the lock check runs, **Then** it fails naming
   the package.
3. **Given** a wheel whose bytes do not match the recorded hash, **When** the install step runs, **Then** it refuses
   the wheel and names it.
4. **Given** the real lock, **When** the lock check runs, **Then** it passes with zero findings.

---

### User Story 3 - Every licence is recorded (Priority: P2)

The lead reads one licence record listing every direct and transitive package of the docs environment with its version,
licence name and the source of that licence (the licence file in the wheel or the project page).

**Why this priority**: The project keeps the MIT licence and records provenance; unreviewed licences must not enter.

**Independent Test**: compare the licence record with the lock; every locked package has one licence row; a planted
lock entry without a licence row fails the lock check.

**Acceptance Scenarios**:

1. **Given** the lock and the licence record, **When** the lock check runs, **Then** every locked package (direct and
   transitive) has exactly one licence row.
2. **Given** a planted package with no licence row, **When** the lock check runs, **Then** it fails naming it.

### Edge Cases

- Sphinx-Test-Reports is not in the lock unless its fixture pilot passes (steer 11.10 Q1); adding it later is a lock
  change with its own licence row and review.
- A package that needs a compiler to install (a source-only package without a wheel) is refused; only prebuilt wheels
  are allowed.
- A different Python version from the pinned one: the docs command stops with a message naming both versions.
- The docs command run from inside a product build folder or with a CMake cache present still never reads or writes
  product build files.
- The environment never reads `out/r6-holdout`, run folders or the ledgers' write paths; read-only ledger adapters
  arrive in MG-1175.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one lock file for the docs environment that names the pinned Python version and
  every direct and transitive package with one exact version and the hash of its wheel.
- **FR-002**: The lock MUST include Sphinx, MyST and Sphinx-Needs, and MUST NOT include Sphinx-Test-Reports unless its
  fixture pilot has passed (steer 11.10 Q1).
- **FR-003**: The repository MUST hold one licence record with, for every locked package, its name, version, licence
  name and licence source.
- **FR-004**: A lock check MUST fail on: an entry without one exact version, an entry without a wheel hash, a wheel
  whose bytes do not match its hash, a locked package without a licence row, and a licence row for a package not in the
  lock.
- **FR-005**: There MUST be exactly one documented local docs command that installs only from the locked local wheel
  set and builds the HTML manual into the build folder; it MUST NOT download anything, call a compiler, CMake, CTest or
  any provider, or write the ledgers.
- **FR-006**: The docs command MUST stop with a plain message (naming the item) when the Python version, a wheel, or a
  hash does not match the lock.
- **FR-007**: The docs environment MUST NOT be a CMake target, build step, test-preset step or gate step, and no product
  build, test or runtime may read `manual/` or the docs environment's files.
- **FR-008**: Rendered output MUST stay in the build folder and MUST NOT be committed.
- **FR-009**: The environment MUST hold only Sphinx configuration and small read-only adapters (CLAUDE.md docs Python
  exception); any other Python file in it fails the review of this feature.
- **FR-010**: A change to the lock (a new package, a version or a hash) MUST be a reviewed commit that updates the lock
  and the licence record together.

### Key Entities

- **Lock entry**: package name, exact version, wheel file name, wheel hash, direct or transitive.
- **Licence row**: package name, version, licence name, licence source.
- **Local wheel set**: the wheel files the docs command installs from (kept outside the committed tree or in an approved
  cache; never fetched by the command).
- **Lock finding**: lock file, package, rule, plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a clean checkout with no C++ compiler and outbound network blocked, the docs command produces the HTML
  manual with exit 0 and 0 outbound connections.
- **SC-002**: Each of the planted lock cases (unpinned, unhashed, hash mismatch, missing licence row) fails the lock
  check, naming its package.
- **SC-003**: 100% of locked packages (direct and transitive) have exactly one licence row.
- **SC-004**: 0 product build, test or gate steps reference the docs environment (checked by the independence test of
  MG-1173).

## Assumptions

- The feature is parked: it starts only after rc.2 and the owner's unpark.
- The CLAUDE.md docs Python exception is already in place (owner 2026-12-09) and is the only authority for this Python.
- The metamodel of MG-1171 is the first input the docs build reads; the docs CI job (MG-1173) reuses this docs command.
- Where the local wheel set is kept (an approved cache path) is settled in clarify; it is never downloaded by the
  command itself.
