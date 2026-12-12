# Feature Specification: Protected catalog, retired-spec resolver, tag policy

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1180-mg-1180-protected-catalog-retired-spec-resolver-tag-policy`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1180 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 2; research table DV-10; predecessors MG-1086,
MG-1003 and X06; RP-232 pin inventory part). Scope as drafted: "Protected path/byte catalog, resolver for retired spec
records (exact commit/path/bytes), explicit owner tag policy, migration and negative tests". Acceptance as drafted:
"planted archive success and failures; historical record bytes equal after resolution; registration paths (repath.cpp)
unchanged". Sources: `docs/lab/engineering/backlog.md` DV-10 note 9 and the Wave 2 row (steer 11.8.4), steer 11.10 Q6
and Q8 (read at 3294afcef), the R8F02 resolution of 2026-12-09 ("11.10 governs (Recommended)"), MG-1003 (citation
map, read and verify commands), MG-1086 (spec lifecycle plan and apply) and its amendment 001 (parked; signed waves of at
most 10 folders).

**Core rule**: this feature retires nothing. It records what is protected and makes a retired record readable again,
byte for byte, from history. Frozen records are never rewritten, and the registration paths in
`tools/ledger/repath.cpp` stay unchanged.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where do the two catalogs live and in what format? → A: Two plain tab-separated text files beside the ledger
  tool's data: `tools/ledger/data/retirement-catalog.tsv` (one row per retired file, header row naming the FR-001
  fields) and `tools/ledger/data/protected-catalog.tsv` (one row per protected path). Plain text keeps them readable and
  diffable; they are machine inputs, so they do not count as documents.
- Q: How does the check know an earlier catalog row was changed or removed? → A: It compares the catalog at the
  working tree with the catalog at a base revision (`--base REV`, default the merge base with main): every base row
  must appear unchanged and in the same order at the start of the new file; only new rows at the end are allowed.
- Q: Where is an owner tag authorization written? → A: As a row in `tools/ledger/data/tag-authorizations.tsv` (tag,
  commit, owner words verbatim, time in EST, session); the file starts empty. Only tags whose names start with
  `archive/` are covered by the policy; release tags keep their own owner rule.
- Q: Which frozen records are in the protected catalog? → A: Every file under `.autonomy/evidence/` named by a passed
  ledger record, every frozen run record named in the MG-769 freeze record, the parked sources of MG-1183's
  `protected.tsv`, and the registration paths read from `tools/ledger/repath.cpp`. A path joins by appending a row;
  rows are never removed.
- Q: How do the commands report results and how fast must they be? → A: Exit 0 with no findings, 1 with findings, 2 on
  a bad option or unreadable input; resolving one record and checking a 1,000-row catalog each finish in under 10
  seconds on the Windows machine of record.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead who will run the signed retirement waves (MG-1086 with DV-11 folded in) after X06,
any reader of an old ledger record or evidence file that names a spec path, and the owner who decides on any archive tag.

### User Story 1 - A retired spec record still resolves to its exact bytes (Priority: P1)

After a spec folder is retired in a signed wave, the ledger validators and any reader that asks for one of its records
get the same bytes as before, read from the commit named in the retirement catalog, with no network fetch.

**Why this priority**: Retirement is allowed only if nothing is lost; the resolver is the proof that history still
answers.

**Independent Test**: in a disposable repository, retire a planted folder through the catalog, then resolve each of
its records; every resolved file's bytes and SHA-256 equal those recorded before retirement.

**Acceptance Scenarios**:

1. **Given** a planted folder retired with a complete catalog entry, **When** a ledger validator in archived mode reads
   one of its records, **Then** it gets the recorded bytes (same SHA-256 and size) from the recorded commit.
2. **Given** a catalog entry whose commit is not in the local repository, **When** the record is resolved, **Then**
   resolution fails closed with a plain finding naming the feature id, path and commit, and no fetch is attempted.
3. **Given** a catalog entry whose recorded SHA-256 differs from the bytes at the recorded commit and path, **When** the
   record is resolved, **Then** it fails naming the mismatch and returns no bytes.

---

### User Story 2 - The catalog shows what is protected and what was retired (Priority: P1)

One append-only catalog lists every protected path with its bytes (path, blob, SHA-256, size) and, for each retired
folder, the original MG id, file, revision, old path, blob, SHA-256, size, disposition, successor ids, reader mapping,
approvals and rollback commit.

**Why this priority**: The catalog is the record the resolver reads and the audit (MG-1181) checks.

**Independent Test**: append a planted retirement entry, then try to edit or remove an earlier entry; the edit and the
removal fail the catalog check; the append passes.

**Acceptance Scenarios**:

1. **Given** the catalog, **When** a new retirement entry is appended with every field, **Then** the catalog check
   passes.
2. **Given** the catalog, **When** an earlier entry is changed or removed, **Then** the catalog check fails naming the
   entry.
3. **Given** an entry missing an approval or rollback commit, **When** the catalog check runs, **Then** it fails naming
   the missing field.
4. **Given** a protected path (a parked source of MG-1183, a frozen record, a registration path), **When** a retirement
   entry names it, **Then** the catalog check fails.

---

### User Story 3 - Tags only on the owner's word (Priority: P2)

An archive tag that points at a verified pre-retirement commit is an optional aid to finding old files, never the only
locator. A tag is created only when a written owner authorization names it; the resolver never depends on a tag.

**Why this priority**: Tags need separate owner authorization (CLAUDE.md); the resolver must work without them.

**Independent Test**: resolve every planted retired record with all tags removed from the disposable repository;
resolution still succeeds. Run the tag policy check with a planted tag that has no authorization row; it fails.

**Acceptance Scenarios**:

1. **Given** no tags in the repository, **When** retired records are resolved, **Then** all resolve by commit.
2. **Given** a planted archive tag with no owner authorization row, **When** the tag policy check runs, **Then** it
   fails naming the tag.
3. **Given** an owner authorization row naming a tag and a commit, **When** the check runs and the tag points at that
   commit, **Then** it passes; if it points elsewhere, it fails.

### Edge Cases

- A shallow or partial clone that lacks the recorded commit: resolution fails closed (as MG-1003's verify), never
  guesses another commit.
- A retired folder whose records were moved by a later rename: the catalog's old path is used at the recorded commit;
  the current tree is never consulted.
- A retirement entry for a feature whose ledger record is frozen: the ledger record is not rewritten; only the catalog
  gains an entry.
- A catalog line with a duplicate key (same MG id and file): fails.
- Rolling back a wave: the rollback commit restores the folder; the catalog gains a rollback entry, earlier entries
  stay.
- Searches and checks never read `out/r6-holdout` or its backup.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one append-only retirement catalog (`tools/ledger/data/retirement-catalog.tsv`)
  keyed by the original MG id and file, with for each entry: MG id, file, revision, old path, blob id, SHA-256, size, disposition, successor ids, reader mapping,
  approvals (the path and blob of MG-1086's authorization record for the wave) and rollback commit; each field has the
  format rule given in `data-model.md`. The disposition is `retired`, or `rolled-back` for a row appended when a wave
  is rolled back; the earlier row stays.
- **FR-002**: The repository MUST hold one protected path and byte catalog (`tools/ledger/data/protected-catalog.tsv`:
  path, kind, blob id, SHA-256, size, reason, protecting feature) that covers at least the parked sources of MG-1183's `protected.tsv`, every
  `.autonomy/evidence/` file named by a passed ledger record, every run record named in the MG-769 freeze record, and
  the registration paths of `tools/ledger/repath.cpp`; rows are only appended. Kind `bytes` (evidence and freeze run
  records) means the file must stay byte-identical to its row; kind `present` (parked sources and registration paths,
  which may be edited in place) means the path must exist and must never be retired, moved or archived. A path is
  protected when it equals a row path or lies inside a row folder.
- **FR-002a**: A protected check MUST fail when a `bytes` row's file is missing or differs from its recorded SHA-256 or
  size, or when a `present` row's path is missing.
- **FR-003**: A catalog check MUST compare each catalog with its copy at a base revision (`--base REV`, default the
  merge base with main) and MUST fail when an earlier catalog entry is changed, removed or reordered, when an entry misses a
  field, when a key is duplicated, or when a retirement entry names a protected path.
- **FR-004**: The ledger validators MUST gain an archived mode that resolves a retired record from its catalog entry by
  commit and old path, and returns its bytes only when SHA-256 and size match. For every feature without retirement rows
  the validators behave exactly as before.
- **FR-005**: Resolution MUST fail closed with a plain finding (feature id, path, commit, reason) when the commit is
  missing, the path is missing at that commit, or the bytes do not match; it MUST NOT fetch, pull or clone, and MUST NOT
  read the working tree for a retired record.
- **FR-006**: Resolution MUST NOT depend on any tag. A tag policy check MUST fail on any archive tag (a tag whose name
  starts with `archive/`) without a row in `tools/ledger/data/tag-authorizations.tsv` (tag, commit, owner words
  verbatim, time in EST, session), or pointing at a different commit than its row.
- **FR-007**: The feature MUST include a migration test: on a disposable repository, retire planted folders through the
  catalog, then show that every reader previously reading those paths reads the same bytes through the resolver.
- **FR-008**: The feature MUST include negative tests for: missing commit, missing path, byte mismatch, edited catalog
  entry, removed catalog entry, protected path in a retirement entry, changed protected `bytes` file, unauthorized
  tag (8 cases).
- **FR-009**: The registration paths in `tools/ledger/repath.cpp` MUST be byte-identical before and after the feature
  (checked by `mg_ledger registration-unchanged`).
- **FR-010**: The feature MUST NOT delete, move or retire any real `specs/` folder, MUST NOT rewrite any frozen ledger or
  evidence record and MUST NOT create a tag; all retirement tests run on disposable repositories.
- **FR-011**: The resolver is a normally gated product change to the ledger tool (not documentation work); it MUST pass
  a full batch gate before its record.
- **FR-012**: Every finding MUST carry one of the finding codes listed in `data-model.md`, MUST be in plain words and every check MUST use plain string steps (no regular
  expressions).
- **FR-013**: Every command MUST exit 0 with no findings, 1 with findings and 2 on a bad option or unreadable input;
  resolving one record and checking a 1,000-row catalog MUST each finish in under 10 seconds on the Windows machine of
  record.

### Key Entities

- **Retirement entry**: MG id, file, revision, old path, blob id, SHA-256, size, disposition, successor ids, reader
  mapping, approvals, rollback commit.
- **Protected entry**: path, kind (`bytes` or `present`), blob id, SHA-256, size (the last three `-` for `present`),
  reason, protecting feature.
- **Tag authorization**: tag name, commit, owner words, time (EST), session.
- **Finding**: code, feature id (if any), path, commit (if any), plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted retired records resolve to bytes equal to their pre-retirement SHA-256 and size.
- **SC-002**: Each of the 8 planted negative cases (FR-008) fails with its own finding.
- **SC-003**: 0 changes to the registration paths (registration-unchanged check passes).
- **SC-004**: 0 network fetches during resolution (checked with every transport disabled).
- **SC-005**: 0 real spec folders, frozen records or tags are created, removed or changed by the feature.

## Assumptions

- Parked: starts only after rc.2, the owner's unpark, X06 and the explicit owner amendment for retirement (steer 11.10
  Q6).
- MG-1003 and MG-1086 must be recorded pass before implementation starts. MG-1003 supplies the citation map, read and verify commands, and MG-1086 the lifecycle plan and apply; this feature
  builds the catalog and archived-mode resolver on them rather than duplicating them.
- The signed waves themselves (DV-11) belong to MG-1086 amendment 001; the per-wave loss audit is MG-1181.
