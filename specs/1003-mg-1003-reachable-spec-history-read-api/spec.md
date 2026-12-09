# Feature Specification: Reachable spec history read API (MG-1003)

**Feature Branch**: `round8/mg-1000-1004-governance` (group G1; spec folder bound by `mg_ledger bind MG-1003`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1003 (Round 8, F02-a). Reachable spec history read API (spec_record): cite a feature's
spec records at its exact commit/path with digest, map/verify citations, audit reachability (squash negative control,
shallow clone reports unavailable objects, missing metadata blocks with a remedial item); spec reader census check
(every tool reading specs/ declared as operational or historical). Acceptance R8F02-AC01, AC02, AC03, AC05. Later-id
ordering after MG-1006 (soft: dynamic read trace before the reader list is declared complete)."

Source: docs/lab/engineering/rounds/round8/round8-plan.md (MG-1003) and the master plan section R8F02 on
`round8/refactor` (problem: the owner wants main without specs/; requirements must stay readable from Git history,
and readers must migrate before any deletion, not after).

## Clarifications

### Session 2026-12-09

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default.

- Q: Which commit does a citation name when the folder changed several times? → A: The newest commit reachable from
  the mapped revision that touched the folder and in which the folder still exists (a deleting commit is skipped).
- Q: What exactly is digested? → A: SHA-256 of the raw blob bytes stored in Git at the cited commit (no line-end
  normalization), lower-case hex.
- Q: Which sources does the reader census scan, and what counts as a reference? → A: tools/, cmake/, src/, tests/
  (C++ and CMake sources), every CMakeLists.txt, .github/workflows, .specify/scripts and .claude/skills; a reference is
  the literal `specs/` on a line that is not a comment line. Indirect readers (paths built from the ledger's
  `spec_path`) are found by MG-1006's dynamic trace, which is why the list stays `complete: false`.
- Q: Which classes may a declared reader have? → A: `operational` (reads the active tree today), `historical` (reads
  through the history reader), `speckit` (Spec Kit workflow) and `fixture` (writes or names planted `specs/` paths in a
  disposable test tree only; not a reader of the real folder).
- Q: What does a clean verify print? → A: one line `spec history: OK (<n> citations)` and exit 0; findings one per line,
  then `spec history: <n> findings` and exit 1.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cite and read a feature's spec records from history (Priority: P1)

The ledger engineer maps every feature that has a spec folder to an exact commit, path and content digest of each
record (spec, plan, tasks, checklists, amendments), and later reads any record back from that commit even when the
working tree no longer has the folder. (R8F02-AC01 citation mapping.)

**Why this priority**: without exact, verifiable citations no spec folder can ever be removed from main.

**Independent Test**: on a disposable repository with a feature folder (spec, plan, tasks, an amendment) committed on an
ordinary ancestor and then removed from the tree, the map names the commit and digests, the read returns the exact
bytes, and verification passes.

**Acceptance Scenarios**:

1. **Given** a feature whose records were committed on an ordinary ancestor of HEAD, **When** the citation map is made,
   **Then** it lists the feature id, the commit, the folder path and one entry (path, digest) per record file.
2. **Given** that citation and a working tree where the folder was deleted, **When** a record is read through the
   history read command, **Then** its bytes equal the committed file and its digest equals the cited digest.
3. **Given** a citation with a wrong commit, a wrong path or a changed digest, **When** citations are verified,
   **Then** verification fails and names the feature id and the failing field (`SPEC_UNREACHABLE`, `SPEC_MISSING` or
   `SPEC_DIGEST`).

---

### User Story 2 - Squash negative control (Priority: P1)

A Git workflow reviewer proves that a squash merge followed by deletion of the feature branch makes the cited commit
unreachable, and that verification catches it before any real deletion. (R8F02-AC02.)

**Why this priority**: object presence alone does not prove ancestry; a squash merge silently breaks citations.

**Independent Test**: disposable repository where the spec exists only on a feature branch, merged by `--squash`, the
branch ref then deleted; verification reports the citation unreachable with the merge-base/ancestor evidence.

**Acceptance Scenarios**:

1. **Given** the citation points to a commit that is only on a deleted, squash-merged branch, **When** verified,
   **Then** it fails with `SPEC_UNREACHABLE <id> <commit>` even though the commit object still exists locally.
2. **Given** the same feature merged by an ordinary merge, **When** the branch ref is deleted and citations verified,
   **Then** verification passes.

---

### User Story 3 - Shallow clone (Priority: P2)

A builder works in a shallow checkout without the old spec commits. Ordinary ledger queries need no history and no
spec read; an explicit history verification reports the object as unavailable rather than passing silently, and no
fetch is attempted. (R8F02-AC03.)

**Why this priority**: CI and quick checkouts are shallow; the history reader must never break them or fetch.

**Independent Test**: depth-1 clone of the disposable repository; `mg_ledger summary` and `mg_ledger current` succeed; verification exits
with `SPEC_UNAVAILABLE` for the cited commit; no network protocol is permitted during the run.

**Acceptance Scenarios**:

1. **Given** a shallow clone lacking the cited commit, **When** the ordinary queries `summary` and `current` run, **Then** they succeed
   without reading specs history.
2. **Given** the same clone, **When** citations are verified, **Then** each citation whose commit is absent is reported
   `SPEC_UNAVAILABLE <id> <commit>` and the run exits 1; it never reports pass for an object it could not read.

---

### User Story 4 - Missing metadata blocks migration (Priority: P2)

Before any deletion, the pre-deletion audit lists every feature whose records cannot be cited: a stale path with no
commit that ever contained it, or a path recorded in the ledger but absent from every reachable commit. Each such
feature blocks migration with a remedial item; nothing is guessed. (R8F02-AC05.)

**Why this priority**: invented provenance is worse than a kept folder.

**Independent Test**: disposable ledger with one feature whose spec_path never existed in history; the audit reports
`SPEC_NO_HISTORY <id> <path>` with a remedial line and exits 1; no citation is produced for it.

**Acceptance Scenarios**:

1. **Given** a feature whose spec_path never existed in any reachable commit, **When** the audit runs, **Then** it
   prints `SPEC_NO_HISTORY <id> <path>` and `remedial: <id> ...` and exits 1.
2. **Given** that feature, **When** the citation map is made, **Then** the feature has no citation (no fallback commit).

---

### User Story 5 - Spec reader census (Priority: P3)

The reviewer sees every tool source that reads `specs/` declared as `operational` (needs the active tree today),
`historical` (reads cited records through the history reader), `speckit` (Spec Kit workflow itself) or `fixture`
(planted paths in disposable test trees), so deletion
cannot surprise a hidden reader. An unknown reader or a stale declaration fails the check.

**Why this priority**: reader migration precedes deletion; the list is the migration worklist. The dynamic read trace
(MG-1006) later confirms it; until then the list is not declared complete.

**Independent Test**: `mg_repo_check spec-readers` on the repository passes; a planted extra reader fails with the file
named; a declaration for a file that no longer reads `specs/` fails as stale.

**Acceptance Scenarios**:

1. **Given** the declared reader list, **When** the census runs, **Then** every scanned source that references `specs/`
   is declared, and each declaration has a class and a reason.
2. **Given** a new source file referencing `specs/` without a declaration, **When** the census runs, **Then** it fails
   with `UNDECLARED <path>`.
3. **Given** a declaration whose file no longer references `specs/`, **When** the census runs, **Then** it fails with
   `STALE <path>`.

### Edge Cases

- A feature with `spec_path` null: not cited, counted as "no records" (not an error; older features had none).
- A record file added in a later commit than the main spec (amendments): the citation uses the newest reachable commit
  that touched the folder, so every record present then is listed.
- The folder touched by a commit that deleted it: the citation commit is the last commit where the folder existed.
- A record path containing spaces or non-ASCII characters: read and digested byte-exact.
- Citation file with an unknown schema or malformed entry: usage error (exit 2), not a pass.
- Repository without Git (source archive): history commands exit 2 with a message; ordinary ledger commands unaffected.
- A `spec_path` folder present only untracked in the working tree: not history; reported `SPEC_NO_HISTORY` by the audit.
- Large folders: output is bounded to one line per record; record bytes printed only by the explicit read command.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ledger tool MUST provide a citation map command that, for each feature with a `spec_path`, emits a
  citation: feature id, commit (full SHA of the newest commit reachable from the given revision that touched the
  folder and in which it exists), folder path and the list of record files with the SHA-256 of their raw blob bytes.
- **FR-002**: The ledger tool MUST provide a read command that returns the bytes of one cited record from the cited
  commit without using the working tree; when the stored bytes do not match the cited digest it prints nothing to
  stdout, reports `SPEC_DIGEST <id> <path>/<file>` and exits 1.
- **FR-003**: The ledger tool MUST provide a verify command that checks, for every citation, in this order: the commit
  object is present (`SPEC_UNAVAILABLE`; an absent commit gets only this finding), the commit is an ancestor of the
  given revision (`SPEC_UNREACHABLE`), every record exists
  (`SPEC_MISSING`) and matches its digest (`SPEC_DIGEST`); each finding names the feature id; a clean run prints
  `spec history: OK (<n> citations)` and exits 0, otherwise `spec history: <n> findings` and exit 1.
- **FR-004**: The ledger tool MUST provide a pre-deletion audit that reports every feature whose `spec_path` has no
  reachable commit containing it as `SPEC_NO_HISTORY <id> <path>` with a `remedial:` line and exits 1; it never
  substitutes a guessed commit.
- **FR-005**: All history commands MUST run Git only locally: every Git call disables all transport protocols, so an
  attempted fetch or lazy object download fails instead of connecting; no fetch, pull or clone is ever started;
  output bounded; Git missing or the directory not a repository is a usage error (exit 2).
- **FR-006**: Ordinary ledger commands (validate, evidence, owner-review, bind, set, record) MUST NOT read spec history.
- **FR-007**: The repository check tool MUST provide `spec-readers`, comparing the tracked sources under the scope
  fixed in Clarifications (tools/, cmake/, src/, tests/ C++ and CMake files, every CMakeLists.txt, .github/workflows,
  .specify/scripts, .claude/skills) whose non-comment lines contain `specs/`
  with a declared list (`tests/governance/r8/spec_readers.json`: path, class `operational|historical|speckit|fixture`,
  reason);
  `UNDECLARED` and `STALE` findings fail it.
- **FR-008**: The citation file format MUST be versioned (`mg.r8.spec_citations/1`) and byte-stable for the same input
  (citations in ledger order, which is numeric id order; LF line ends).
- **FR-009**: Tests MUST cover AC01, AC02, AC03 and AC05 on disposable repositories with planted cases and must leave
  the repository's own ledger and refs unchanged: AC01 `governance.r8_spec_history_citation`, AC02
  `governance.r8_spec_history_squash`, AC03 `governance.r8_spec_history_shallow`, AC05
  `governance.r8_spec_history_missing`; the census by `governance.r8_spec_readers` and its `_selftest`. The CTest logs
  of these tests are the feature's evidence.
- **FR-010**: Until MG-1006's dynamic read trace exists, the reader list MUST be marked `complete: false`, and the
  feature record notes the soft later-id ordering after MG-1006 (FR-016 of MG-1001).

### Key Entities

- **Spec citation**: feature id, commit, folder path, records [{file, sha256}].
- **Citation file**: schema, revision it was mapped from, citations sorted by id.
- **Audit finding**: code, feature id, path or commit, remedial text.
- **Reader declaration**: source path, class, reason; list-level `complete` flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted bad citations (wrong commit, wrong path, changed digest, squash-only, shallow-absent) are
  refused with the feature id named; 0 are reported as pass.
- **SC-002**: A record read from history is byte-identical to the committed file in 100% of test cases.
- **SC-003**: 0 network operations and 0 changes to refs, index or working tree during any history command in the tests.
- **SC-004**: 100% of scanned sources that reference `specs/` are declared in the reader list.
- **SC-005**: Mapping the live repository produces a citation for every feature whose folder exists in history; every
  other feature with a `spec_path` appears in the audit with a remedial line.

## Assumptions

- The schema for the ledger's own SpecReference field is chosen after the census (master plan); this feature keeps
  citations in a separate citation file and does not add ledger fields (no ledger schema change in MG-1003).
- "Reachable" means an ancestor of the given revision (default HEAD), not merely present in the object store.
- AC04 (lifecycle) and AC06 (physical deletion) belong to later F02 features; this feature does not delete specs/.
- AC03 is exercised on ledger queries and history commands in a shallow clone; a full configure/build in a shallow
  clone is out of scope for this feature's tests (covered by later F02 work), recorded as a deviation note.
- Spec Kit's own scripts read `specs/` by design and are classed `speckit`.
- MG-1006 (dynamic trace) is not yet done; implemented against the planned contract and recorded as soft ordering.
