# Feature Specification: MG-578 SpecKit migration tooling

**Feature Branch**: `worktree-agent-aa980e6dbede9b31c` (spec directory `578-mg-578-speckit-migration-tooling`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-578 SpecKit migration tooling: Archive previous active plan, append 280 IDs preserving original records and update validators/index. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Exact contiguous IDs, original historical records unchanged; no resetting statuses. Preserve existing functionality and approved Round 3 decisions. Context: executed early as the Round 3 bootstrap prerequisite (autocreator.md section 7). The migration itself (archive docs/archive/autocreator-round2.md, ledger append MG-302..MG-581 with provenance manifest docs/round3/ledger-append.json, ledger.py/baseline_check.py/test_ledger.py updates) already landed in owner activation commit de63700 against baseline 2aa68f9; this feature audits it with an executable stdlib-only checker scripts/round3_migration_check.py and CTest governance.round3_migration plus negative tests, and verifies test coverage of ledger.py REAL_GATES/NON_MOCK_KINDS and the owner-review title. Must not modify .autonomy/ledger.json or the manifest."

## Background

The Round 3 migration was performed by the owner in the activation commit `de63700` on top of the
authorized baseline `2aa68f9` (298 pass, 1 pending, 2 blocked, 0 failed among MG-001..MG-301). That commit
archived the Round 2 plan to `docs/archive/autocreator-round2.md`, replaced the root `autocreator.md` with the
standalone Round 3 plan (MG-302..MG-581), appended 280 pending records to the execution ledger, stored the
appended records as an immutable provenance manifest (`docs/round3/ledger-append.json`) and extended the ledger
validator, the round-1 baseline checker and one ledger test. This feature is executed early (autocreator.md
section 7: "First migrate tooling as bootstrap with backfilled actual SpecKit artifacts for MG-578") to backfill
the real Spec Kit workflow for that migration and to turn its claims into a permanent, executable audit. It does
not perform the migration a second time.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: How does the audit treat the owner-approved wording edit pushed after activation (commit 51e085d: MG-316 acceptance in the manifest, ledger and plan)? → A: Lead instruction 2026-11-30: compare the ledger with the CURRENT manifest; against the de63700 snapshot, accept and report only the documented free-text edit (FR-015); never reintroduce the earlier wording.

- Q: Where does the audit read the baseline and activation ledgers from, and what happens when they are not reachable? → A: From git (`git show <rev>:.autonomy/ledger.json`) at the baseline `2aa68f9` and activation `de63700` revisions; tests may pass replacement files. If git or a revision is unavailable the audit fails with a message naming the revision (no silent pass). The hosted CI checkout already uses full history (`fetch-depth: 0`).
- Q: What exactly is "canonical JSON" for record comparison? → A: The record serialized with sorted keys, compact separators and non-ASCII preserved; two records are equal only if these strings are identical. Nothing is ignored.
- Q: When a historical record legitimately progresses, which fields may differ? → A: Only if its `state` changed and its `evidence` list strictly extends the baseline list (baseline entries kept as a prefix, at least one new entry). In that case progress fields may differ, but identity fields (id, name, phase, predecessors, slug, spec_path, scope, acceptance) must still be identical. MG-301 is the only record allowed to differ without that rule; its identity fields must still match.
- Q: What counts as a status reset? → A: A baseline `pass` becoming any other state, or a baseline `blocked`/`failed` becoming `pending`/`in_progress`. Moves between `blocked` and `failed`, or to `pass`, are progress (still subject to the evidence rule above).
- Q: What does the audit print? → A: One line per check group, one `allowed:` line per explicitly allowed difference, `FAIL:` lines naming ID and field, and a final summary line beginning `round3 migration: OK` (exit 0) or `round3 migration: FAILED (N problems)` (exit 1). CTest matches the OK line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prove the cumulative plan and ledger are complete and contiguous (Priority: P1)

The lead (or the owner) wants a single command, also run by CTest, that confirms the ledger and the
concatenated plans (round-1 archive, round-2 archive, active plan) contain exactly MG-001..MG-581, each once,
in order, and that both sources agree.

**Why this priority**: Every later Round 3 gate depends on the ledger and plan being a complete, consistent
authority; a missing or duplicated ID silently corrupts sequencing and evidence.

**Independent Test**: Run the audit on the live repository (passes) and on temporary copies with a removed,
duplicated or out-of-order ID (each fails with a message naming the ID).

**Acceptance Scenarios**:

1. **Given** the repository at HEAD, **When** the audit runs, **Then** it reports 581 contiguous IDs in the ledger and 581 in the plans and exits 0.
2. **Given** a ledger copy with MG-400 removed, **When** the audit runs, **Then** it exits non-zero and names the missing ID.
3. **Given** a ledger copy where MG-400 appears twice, **When** the audit runs, **Then** it exits non-zero and reports the duplicate.

---

### User Story 2 - Prove historical records were preserved (Priority: P1)

The owner wants proof that the 301 records that existed at the activation baseline were carried over
byte-for-byte as data (canonical JSON) and that no status was reset, while later legitimate progress (for
example MG-301 reconciliation, or a feature whose state changed with new evidence) is reported explicitly
rather than hidden.

**Why this priority**: The acceptance of MG-578 is "original historical records unchanged; no resetting statuses".

**Independent Test**: Compare each record at the baseline revision with HEAD; tamper with a historical record
or reset a status in a temporary copy and confirm the audit fails.

**Acceptance Scenarios**:

1. **Given** HEAD where MG-001..MG-301 equal the baseline, **When** the audit runs, **Then** it reports 301/301 unchanged.
2. **Given** a copy where a historical record's scope text is edited, **When** the audit runs, **Then** it fails naming the record and field.
3. **Given** a copy where a historical record's state goes from pass to pending, **When** the audit runs, **Then** it fails with a status-reset message.
4. **Given** a copy where a historical record changed state and gained new evidence entries while keeping every baseline evidence entry, **When** the audit runs, **Then** it passes and lists that record as an explicitly allowed change.
5. **Given** a copy where MG-301 changed, **When** the audit runs, **Then** it passes and lists MG-301 as an allowed change (unless its state was reset).

---

### User Story 3 - Prove the appended records match the provenance manifest and the plan (Priority: P1)

The lead wants proof that MG-302..MG-581 were appended once, equal the manifest entries as of activation
(all pending, no evidence), and that every entry's dependency, slug and scope agree with the active plan.

**Why this priority**: The manifest is provenance only; a second application, or drift between plan and
ledger, must be detected.

**Independent Test**: Run the audit live (passes); then on copies with the manifest re-appended, a changed
slug, or a changed dependency (each fails).

**Acceptance Scenarios**:

1. **Given** HEAD, **When** the audit runs, **Then** it reports 280/280 Round 3 records matching the manifest and the plan.
2. **Given** a copy where the 280 manifest entries were appended again, **When** the audit runs, **Then** it fails (count and duplicates).
3. **Given** a copy where a Round 3 record's slug differs from the plan, **When** the audit runs, **Then** it fails naming the ID and field.

---

### User Story 4 - Existing validators remain authoritative and covered (Priority: P2)

The lead wants the audit to also confirm the existing round-1 baseline digest check and the ledger validator
still pass, and wants tests that pin the activation commit's validator changes (new real-validation gates,
new non-mock evidence kinds, the cumulative owner-review title).

**Why this priority**: Validators changed in the activation commit without dedicated tests for all changes.

**Independent Test**: Run the new unit tests; mutate a value (for example drop a Round 3 real gate) and see the test fail.

**Acceptance Scenarios**:

1. **Given** HEAD, **When** the audit runs, **Then** it reports the baseline digest check and ledger validation as passing.
2. **Given** the ledger validator, **When** a Round 3 feature with a real-validation sub-gate has `real_validation` pass backed only by a new non-mock kind such as `real-desktop`, **Then** validation accepts it, and with only `mock` evidence rejects it.
3. **Given** the owner review, **When** it is rendered, **Then** its title is the cumulative Rounds 1–3 title.

### Edge Cases

- Git is unavailable or the baseline revision is not in the clone (shallow CI checkout): the audit must fail with a clear message naming the missing revision rather than silently pass; tests supply replacement ledger files instead (FR-013).
- The ledger or manifest JSON is unreadable: fail with the path.
- The plan contains an ID heading without a dependency/slug/scope line: fail naming the ID.
- A Round 3 record legitimately progresses (state change with new evidence) later in the round: the audit must not block it but must report it; a Round 3 record reset to a lower state relative to its own recorded evidence is out of scope for this audit (ledger validator owns that).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audit MUST verify the ledger contains exactly 581 records with IDs MG-001..MG-581, unique, contiguous and in order.
- **FR-002**: The audit MUST verify the concatenation of the round-1 archive, round-2 archive and active plan declares exactly MG-001..MG-581, unique, contiguous and in order; round-1 archive MUST contribute MG-001..MG-136, round-2 archive MG-137..MG-301 and the active plan MG-302..MG-581.
- **FR-003**: The audit MUST compare the canonical JSON (sorted keys, compact separators) of each record MG-001..MG-301 at the baseline revision against the current ledger and fail on any difference, except: (a) MG-301 may differ; (b) a record may differ when its state changed and its evidence list strictly extends the baseline evidence list (baseline entries kept as a prefix, at least one new entry). In both exceptions the identity fields (id, name, phase, predecessors, slug, spec_path, scope, acceptance) MUST remain identical. Every allowed difference MUST be listed explicitly in the output as an `allowed:` line.
- **FR-004**: The audit MUST fail on any status reset of a historical record: a baseline `pass` may never become anything else, and a baseline `blocked` or `failed` may never become `pending` or `in_progress`. This applies to MG-301 as well.
- **FR-015**: A post-activation edit to the manifest is accepted only when it is listed in the audit's documented-edit table (ID and free-text fields among name, scope, acceptance), the ID is named in `docs/round3/migration.md` together with the phrase "wording edit", and it is reported as an `allowed:` line. Identifiers, dependencies, slugs, spec paths and states may never differ. Failure messages never echo free text (so reworded phrases are not reintroduced into logs). Currently one entry: MG-316 acceptance, owner-approved neutral legal-clearance wording, commit 51e085d.
- **FR-013**: The audit MUST read baseline and activation ledgers from git at the fixed revisions by default, accept replacement files for tests, and fail (never pass) when a revision is unavailable.
- **FR-014**: The audit MUST end with `round3 migration: OK` and exit 0, or `round3 migration: FAILED (N problems)` and exit 1 (exit 2 when an input is unreadable or a git revision is unavailable), with each problem on a `FAIL:` line naming the ID and field.
- **FR-005**: The audit MUST verify MG-302..MG-581 in the ledger at the activation revision equal the current manifest entries exactly (canonical JSON), all with state pending and empty evidence and checks, except documented post-activation wording edits (FR-015); and that the manifest header counts are 301/280/581 with the activation baseline revision.
- **FR-006**: The audit MUST verify the current ledger's MG-302..MG-581 records keep the manifest's identity fields (id, name, phase, predecessors, slug, spec_path, scope, acceptance) and that predecessors, slug and scope equal the active plan's dependency/slug/scope line for that ID.
- **FR-007**: The audit MUST detect a re-applied manifest (any ID present more than once, or more than 581 records).
- **FR-008**: The audit MUST run the round-1 baseline digest check and the ledger validator and fail if either fails.
- **FR-009**: The audit MUST accept alternative ledger, manifest and plan paths so negative tests run on temporary copies and never touch the tracked ledger or manifest.
- **FR-010**: Negative tests MUST cover: tampered historical record, duplicate ID, missing ID, re-appended manifest, reset status, plan/ledger slug or dependency drift; plus a positive allowed-change case.
- **FR-011**: Tests MUST pin the activation commit's validator changes: every Round 3 real-validation gate ID maps to a ledger record whose `real_validation.state` is not `not_applicable`; each new non-mock kind satisfies a real-validation pass; `mock` alone does not; the owner review title is the cumulative title.
- **FR-012**: The audit MUST be registered as CTest `governance.round3_migration` and the negative tests as a CTest entry, both using the standard library only.

### Non-Functional Requirements

- **NFR-001**: Standard library only; no network access; read-only on tracked files.
- **NFR-002**: The audit completes in under 30 seconds on the development machine.
- **NFR-003**: Every failure message names the feature ID and, where applicable, the field.
- **NFR-004**: Not applicable by design (read-only developer governance check with no UI, no user data, no writes): keyboard access, human approval flows, workspace durability and privacy redaction. The audit reads no credentials or key files and prints only ledger IDs, field names and revision hashes.

### Non-Goals

- Re-running or re-applying the migration; editing the ledger, the manifest, CLAUDE.md, the owner review or the baseline digest.
- Recording MG-578 as passed (the lead records ledger state).
- Auditing Round 3 feature progress beyond identity fields (state transitions of Round 3 records are the ledger validator's responsibility).

### Key Entities

- **Activation baseline**: revision `2aa68f9` whose ledger holds the 301 historical records.
- **Activation revision**: revision `de63700` whose ledger first holds 581 records.
- **Append manifest**: `docs/round3/ledger-append.json`, provenance of the 280 appended records.
- **Plan sources**: round-1 archive, round-2 archive, active plan.
- **Allowed change**: a historical record difference permitted by FR-003, always reported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the live repository the audit reports 581/581 IDs, 301 historical records checked with 0 unexplained differences, 280/280 appended records matching manifest and plan, and exits 0.
- **SC-002**: 100% of the listed negative scenarios (at least 7) are detected with a non-zero exit and an ID-specific message.
- **SC-003**: The audit runs in under 30 seconds.
- **SC-004**: Zero modifications to the ledger and manifest by this feature (verified by git diff).

## Assumptions

- The baseline (`2aa68f9`) and activation (`de63700`) revisions are reachable in the local clone and in hosted CI (`windows-ci` checks out with `fetch-depth: 0`).
- "Allowed later differences" for historical records follow FR-003; any other difference is a failure until the lead explicitly documents it.
- The audit compares Round 3 records against the manifest using the ledger at the activation revision (exact equality) and against the current ledger for identity fields only, so later legitimate progress on Round 3 features does not break the audit.
