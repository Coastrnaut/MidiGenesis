# Feature Specification: MG-301 Final reconciliation

**Feature Branch**: `301-mg-301-final-reconciliation`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-301 Final reconciliation: Reconcile all original/new IDs (MG-001..MG-301), real validation, source and commit history; hand off the exact next action. Acceptance: No missing IDs or fake evidence; release hold explicit and no publication without authorization."

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented defaults (owner rule: work autonomously; no approval is invented).

- Q: Should pending (not yet landed) features make the reconciliation fail? → A: No by default; they are listed as pending with an exact next action and the overall result is "incomplete". A `--require-complete` option fails while any feature other than the owner-blocked MG-010/MG-135 is not passed; the lead uses it for the final run on main.
- Q: How can a committed report be checked for staleness when every commit changes history? → A: The report records the revision it describes; check mode recomputes the history summary up to that recorded revision (which must be an ancestor of HEAD) and the rest from the current files, and separately scans commits after it for attribution findings.
- Q: Which features need a reason when their real-validation sub-gate is not applicable? → A: Features with a defined real sub-gate (the ledger validator's list) that are passed; pending features with an undecided sub-gate are listed as next actions instead.
- Q: What counts as "mock evidence labelled real"? → A: Evidence on a passed real sub-gate whose kind is not a real kind, or whose path, kind or recorded JSON fields (mock/fake/simulated flags or provider names) mark it as mock, or whose file is missing or has a different digest.
- Q: How are ledger records after MG-301 treated now that the owner activated Round 3 (MG-302..MG-581, root plan)? → A: Scope stays strictly MG-001..MG-301 using the archived round-1 and round-2 plans (docs/round3/migration.md); later records are reported once as "out of scope: Round 3" with their state counts and never as missing, failed or next actions. The release hold cites owner decision OD-4 (2026-11-30: hold).
- Q: Is a live CTest expected to fail when the committed report is stale? → A: No; the registered live test verifies integrity only (errors fail, pending does not), so parallel ledger updates do not break gates; staleness is checked by the explicit check command in the lead's final step.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Complete and unique feature inventory (Priority: P1)

The project owner wants one report that proves every feature identifier from MG-001 to MG-301 is accounted for:
each appears exactly once in the authoritative plan, exactly once in the execution ledger and, for round-2 features
(MG-137..MG-301), in exactly one specification directory. Features that are not finished are listed honestly with
their state instead of being hidden or counted as done.

**Why this priority**: Without a complete inventory no other statement of the reconciliation can be trusted.

**Independent Test**: Run the reconciliation on the live repository and on a copy where one identifier is removed,
duplicated or has two specification directories; the live run lists 301 identifiers, every defective copy is
rejected with the identifier named.

**Acceptance Scenarios**:

1. **Given** the live repository, **When** the reconciliation runs, **Then** it reports 301 identifiers, the count
   per state and the exact list of identifiers that are not yet passed.
2. **Given** a plan or ledger with a missing or duplicated identifier, **When** the reconciliation runs, **Then** it
   fails and names the identifier and the source in which it is missing or duplicated.
3. **Given** a round-2 identifier with no or with two specification directories, **When** the reconciliation runs,
   **Then** it fails and names the identifier.

---

### User Story 2 - No fake or stale evidence (Priority: P1)

The owner wants assurance that every feature recorded as passed is backed by real gate evidence: at least one native
check, every check exited successfully, every log exists with its recorded digest, and the recorded source revision
exists in the commit history. Real-validation sub-gates (real model, audio device, DAW, human listening, clean VM,
real integration) count as passed only with evidence of a real kind; mock or build evidence presented as real is
flagged.

**Why this priority**: The acceptance criterion forbids fake evidence; this is its direct proof.

**Independent Test**: Run on copies where a passed feature has a non-zero check, a missing log, a changed log, an
unknown source revision, a real-validation pass backed only by mock evidence, or a sub-gate marked not applicable
without a reason; each is rejected with the feature named.

**Acceptance Scenarios**:

1. **Given** the live repository, **When** the reconciliation runs, **Then** every passed feature's evidence is
   verified and the report states the number of checks and logs verified.
2. **Given** a real-validation sub-gate marked passed whose evidence is mock or build kind, or whose evidence path or
   label says mock/fake/simulated, **When** the reconciliation runs, **Then** it fails with "mock evidence labelled
   real" for that feature.
3. **Given** a real-validation sub-gate that is pending or blocked, **When** the reconciliation runs, **Then** it is
   listed as an owner action, not as a failure.

---

### User Story 3 - Explicit release hold and exact next action (Priority: P1)

The owner wants the report to state plainly that the release is held: no tag, no release and no publication without
the owner's separate authorization; to list blocked items (MG-010 withdrawn by owner decision, MG-135 release
candidate held); and to finish with an ordered, exact list of next actions for the owner.

**Why this priority**: The acceptance requires the release hold to be explicit and the hand-off to be exact.

**Independent Test**: Inspect the generated report: it contains the release-hold statement verbatim, the blocked
items with their reasons and a numbered next-action list; a check mode fails when the committed report is stale.

**Acceptance Scenarios**:

1. **Given** the live repository, **When** the report is written, **Then** it contains the release-hold statement and
   lists MG-010 and MG-135 with their blocker text.
2. **Given** pending features or owner sub-gates, **When** the report is written, **Then** each appears as a concrete
   numbered next action naming the identifier.
3. **Given** a committed report that no longer matches the repository state, **When** the check mode runs, **Then** it
   fails with a stale-report message.

---

### User Story 4 - Commit history summary (Priority: P2)

The owner wants a summary of the commit history: the number of commits, confirmation that no commit message carries
co-author or AI attribution trailers or forbidden wording, and the tip revision the reconciliation describes.

**Why this priority**: History hygiene is a hard project rule, but it supports rather than defines the acceptance.

**Independent Test**: Run on a temporary repository with a commit carrying an attribution trailer; the
reconciliation fails and names the commit.

**Acceptance Scenarios**:

1. **Given** the live history, **When** the reconciliation runs, **Then** it reports the commit count and zero
   attribution or forbidden-wording findings.
2. **Given** a commit whose message contains an attribution trailer, **When** the reconciliation runs, **Then** it
   fails and names the abbreviated commit identifier.

### Edge Cases

- Features still landing in parallel (pending in the ledger) are reported as pending owner/lead actions and do not
  fail the reconciliation; a pending feature with recorded passing evidence is not inferred to be passed.
- Round-1 records (MG-001..MG-136) are frozen history that predates the current history root: a recorded round-1
  revision that is not in the local history is counted and reported, not failed; their logs, digests and exit codes are
  still verified, and the frozen round-1 digest remains the authority for the records.
- A ledger that cannot be parsed, a missing plan, or a repository without history makes the run fail with a clear
  error instead of producing a partial report.
- A shallow clone or detached checkout without the recorded revision reports the revision as missing (failure).
- A sub-gate that holds real-kind evidence but is still pending or blocked (for example a partial device smoke) is
  reported with its evidence kinds and remains an owner action; evidence alone never upgrades it to passed.
- The report never states or implies that the generated music is good.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reconciliation MUST verify that each identifier MG-001..MG-301 has exactly one feature definition
  in the plan (the archived round-1 plan for MG-001..MG-136, the archived round-2 plan for MG-137..MG-301), exactly one
  row in the plan feature tables, and exactly one ledger entry, in order, with matching names.
- **FR-002**: For MG-137..MG-301 it MUST verify exactly one specification directory whose name matches the identifier;
  a feature that has not started (pending) may still lack its directory, which is then listed as a next action, while
  a duplicate directory is always an error.
- **FR-003**: For each passed feature it MUST verify at least one check, every check exit code zero, every log present
  with its recorded digest, at least one native check, and a source revision that exists in the history.
- **FR-004**: It MUST verify real-validation sub-gates: passed only with real evidence kinds whose files exist with
  matching digests; not applicable on a feature with a defined real sub-gate only with a recorded reason; pending and
  blocked listed as owner actions.
- **FR-005**: It MUST flag evidence presented as real whose kind is mock/build or whose path or label marks it as mock,
  fake or simulated.
- **FR-006**: It MUST list blocked features with their blocker text and state the release hold: no tag, no release, no
  publication without the owner's separate authorization.
- **FR-007**: It MUST summarise the commit history: commit count, tip revision, and findings for attribution trailers
  and forbidden wording in commit messages (any finding fails).
- **FR-008**: It MUST write a human-readable report and a machine-readable report with the same content, including an
  ordered list of exact next actions, and offer a check mode that fails when the committed reports are stale (history
  summary pinned to the recorded revision, which must be an ancestor of HEAD).
- **FR-012**: The overall result MUST be "fail" on any integrity error, "incomplete" when only pending features or
  owner actions remain, and "complete" otherwise; an option MUST make "incomplete" fail for the final run.
- **FR-009**: It MUST work offline from local files and local history only, never contact a network service, never
  create tags or releases, and never read credential files.
- **FR-010**: The report MUST NOT claim music quality; it MUST state that technical reconciliation is not a listening
  verdict.
- **FR-011**: A negative test suite MUST demonstrate rejection of each defect class on temporary copies without
  modifying the repository.

### Key Entities

- **Feature record**: identifier, name, state, blocker, source revision, checks, evidence, real-validation sub-gate.
- **Finding**: severity (error or owner action), identifier, message.
- **Reconciliation report**: inventory counts, evidence totals, real-validation table, blocked list, release hold,
  history summary, findings, next actions, overall result.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The live run accounts for 301 of 301 identifiers with zero missing or duplicated entries.
- **SC-002**: 100% of passed features have verified evidence; zero fake, stale or mock-as-real findings on the live run.
- **SC-003**: Each of at least 10 seeded defect classes is rejected by the negative suite, naming the affected item.
- **SC-004**: The report contains the release-hold statement, both blocked items and a numbered next-action list
  covering every non-passed feature and every pending or blocked real-validation sub-gate.
- **SC-005**: The reconciliation completes in under 60 seconds on the reference host.

## Assumptions

- The ledger is the record of state; this feature reads it but never edits it (the lead records gates).
- Features MG-293, MG-295, MG-297..MG-300 and MG-301 itself may still be pending at generation time; the lead re-runs
  the tool on main after merging them, and the committed report is regenerated then.
- Forbidden wording follows the project's existing quality-gate term list.
- Real-validation kinds are those already accepted by the ledger validator.
