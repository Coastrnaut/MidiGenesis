# Feature Specification: Read-only ledger views (MG and RP)

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1175-mg-1175-read-only-ledger-views-mg-and-rp`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1175 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 0; research table DV-05; predecessors MG-1171 and
MG-1173). Scope as drafted: "Read-only adapters for both ledgers (MG and RP, decision 3 keeps them separate) with
provenance and stale status; the ledgers stay the only status writers (research B21)". Acceptance as drafted: "planted
stale ledger sha shown stale; adapter writes nothing (checked by file hashes)". Sources: `docs/lab/engineering/backlog.md`
DV-05 note 5 (the ledger alone owns feature status; a separate coverage verdict per requirement shows missing, stale and
unverified explicitly, with no write-back); steer.md 11.8.2 DOC-V9 row and 11.10 Q4 (read at 3294afcef); the MG ledger
`.autonomy/ledger.json` (written only by `mg_ledger`) and the RP ledger `docs/lab/paper/ledger.json` (research-owned).

**Core rule**: the ledgers are the only writers of feature status. The views only read them; they never write, fix,
reformat or re-save either ledger, and they never merge the two.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Which program builds the views, and how does it read the ledgers without any chance of writing them? → A: A
  read-only `ledgers` step of the MG-1172 docs command (`python -I manual/_env/docs.py ledgers`). It reads each ledger
  through git at the built commit (the stored file content, not an open working-tree file) and records the file's
  digest before and after the build.
- Q: What is a "snapshot", and when is a view stale? → A: A snapshot is a ledger file copied with its commit into
  `manual/ledgers/snapshots/` and named with `--snapshot <file>`. The view is stale when the snapshot's commit is not the
  built commit; without `--snapshot` the view reads the built commit and is current.
- Q: Which copy of the RP ledger is read? → A: The copy in the built commit (`docs/lab/paper/ledger.json`, merged in
  from `research/paper` by research). The view also shows the commit that last changed that file, so readers can see
  how old research's merged copy is; the `research/paper` branch itself is never read.
- Q: How is the coverage verdict decided when a requirement has several links? → A: covered when at least one
  `verifies` link reaches a current passed test result or a `satisfies` link reaches an item in state `pass` in a
  current view; otherwise stale when such evidence exists only through a stale view or stale result; otherwise
  unverified when links exist but none reach passed evidence; otherwise missing (no `verifies` or `satisfies` link).
- Q: How long may the view build take? → A: Under 20 seconds for both ledgers on the docs runner, inside the MG-1173
  build budget.

## User Scenarios & Testing *(mandatory)*

The users are readers of the manual (owner, PM, lead, research) who want to see which features and research items
stand behind a requirement, and the ledger owners (engineering for MG, research for RP), who must stay the only writers.

### User Story 1 - The manual shows each ledger's status as it is, with where it came from (Priority: P1)

The manual has one view for the MG ledger and one for the RP ledger. Each row shows the item id, name, state and the
provenance of the view: the ledger file path, the commit it was read at and the file's digest.

**Why this priority**: Readers need feature status beside requirements without a second, drifting copy of it.

**Independent Test**: build the views from the current ledgers; every MG and RP item appears once in its own view with
the commit and digest shown; the ledger files are unchanged.

**Acceptance Scenarios**:

1. **Given** the MG ledger at the built commit, **When** the views are built, **Then** the MG view lists every MG item
   once with its id, name and state, and shows the ledger path, commit and digest.
2. **Given** the RP ledger, **When** the views are built, **Then** the RP view lists every RP item the same way, in a
   separate view.
3. **Given** an MG item and an RP item with related work, **When** the views are built, **Then** they stay in their own
   views; the two ledgers are never merged into one table.

---

### User Story 2 - A view built from an old ledger says so (Priority: P1)

When a view is built from a ledger read at a commit other than the one being built (for example a pinned or cached
ledger), the view is marked "stale" and shows both commits; it never looks current.

**Why this priority**: The drafted acceptance; an old status shown as current misleads every reader.

**Independent Test**: build the views with a planted ledger snapshot whose recorded commit differs from the built
commit; the view shows "stale" with both commits.

**Acceptance Scenarios**:

1. **Given** a planted ledger snapshot recorded at an older commit, **When** the views are built, **Then** the view is
   marked "stale" and shows the snapshot commit and the built commit.
2. **Given** the ledger read at the built commit, **When** the views are built, **Then** the view is marked "current".
3. **Given** a ledger file that cannot be read or does not parse, **When** the views are built, **Then** the view is
   marked "unavailable" with the reason, and the build reports it as a finding.

---

### User Story 3 - Coverage per requirement is shown honestly, separate from status (Priority: P2)

For each requirement, the manual shows a coverage verdict built from the links between requirements, tests (MG-1174)
and ledger items: covered, missing (no verifying link), stale (based on a stale view or stale result) or unverified
(linked only to items that are not passed). The verdict is never written back to any ledger.

**Why this priority**: DV-05 note 5; coverage is a reading of the ledgers and tests, not a new status.

**Independent Test**: build on planted records where one requirement has no link, one links to a stale view and one
links only to a pending item; each shows its verdict.

**Acceptance Scenarios**:

1. **Given** a requirement with no verifying link, **When** the views are built, **Then** its verdict is "missing".
2. **Given** a requirement linked only to a pending ledger item, **When** the views are built, **Then** its verdict is
   "unverified".
3. **Given** a requirement whose only evidence comes from a stale view, **When** the views are built, **Then** its
   verdict is "stale".

### Edge Cases

- A ledger item id referenced by a manual record but absent from its ledger: reported as a finding ("unknown ledger
  item"), never created.
- A ledger with an item state the view does not know: shown as-is with a notice; the view never maps it to another word.
- The MG ledger is large (tens of thousands of lines): the view build stays within the MG-1173 budget.
- Branch-local pending ledgers (for example Round 8's on `round8/integ`) are not read; only the ledger at the built
  commit or a named, recorded snapshot is.
- The views never read `out/r6-holdout`, run folders or evidence folders.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST provide two separate read-only views, one for the MG ledger and one for the RP ledger;
  they MUST NOT be merged into one table or one status list.
- **FR-002**: Each view MUST show, for every item, its id, name and state exactly as in its ledger, and for the view
  its provenance: ledger path, the commit it was read at, the commit that last changed the file and the file digest.
- **FR-003**: Each view MUST be marked "current" when read at the commit being built, "stale" (showing both commits)
  when read from a snapshot in `manual/ledgers/snapshots/` recorded at another commit, and "unavailable" (with the reason) when the ledger cannot be
  read or parsed.
- **FR-004**: The views MUST NOT write, re-save, reformat or lock either ledger file; the ledger files' digests MUST be
  equal before and after the build.
- **FR-005**: The coverage verdict per requirement MUST be one of covered, missing, stale or unverified, decided in
  that order of precedence by the rule in the clarifications, MUST be shown
  separately from ledger status, and MUST NOT be written to any ledger.
- **FR-006**: A manual record that names a ledger item absent from its ledger MUST be reported as a finding naming the
  record and the id.
- **FR-007**: The feature MUST ship 7 planted fixtures: a positive case (both views current, one requirement covered),
  a stale ledger snapshot, an unreadable ledger, a record naming an unknown ledger item, and requirements with missing,
  unverified and stale coverage.
- **FR-008**: The views (`docs.py ledgers`, under 20 seconds for both ledgers) MUST run only in the docs environment
  and the docs CI job, and MUST read only the two ledger
  files at the built commit or a named snapshot on the MG-1173 input allowlist.

### Key Entities

- **Ledger view**: ledger kind (MG or RP), path, read commit, digest, freshness (current, stale, unavailable), items.
- **View item**: id, name, state (as in the ledger).
- **Coverage verdict**: requirement id, verdict, the links it is based on.
- **View finding**: record or ledger, kind, plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted stale snapshot is shown "stale" with both commits in 100% of builds that use it.
- **SC-002**: Both ledger files' digests are equal before and after every view build (0 writes).
- **SC-003**: 100% of MG and RP items appear exactly once in their own view.
- **SC-004**: Each planted coverage fixture shows its expected verdict (covered in the positive case, missing,
  unverified, stale), and the unknown-item fixture produces its finding.

## Assumptions

- The feature is parked: it starts only after rc.2 and the owner's unpark.
- MG-1171 (record types, ids, links) and MG-1173 (docs job, input allowlist) are in place first; MG-1174 supplies test
  results for coverage, and coverage works without it (tests then count as missing).
- The two ledgers keep their current owners and writers: `mg_ledger` for MG, the research session for RP.
