# Feature Specification: MG-571 Release readiness gate

**Feature Branch**: `571-mg-571-release-readiness-gate`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-571 Release readiness gate: Reconcile privacy, durability, usability, security, licensing and owner validation. Acceptance: No distribution or quality claim without evidence; release holds explicit. Lead brief: a read-only checker that reads the recorded evidence and reports go/no-go per area honestly (workspace and durability, provider safety, performance gate MG-551, accessibility gate MG-541/MG-568, fault suites MG-558..567, journeys MG-466/481/511/552..557, docs checks MG-572..578, CI evidence MG-570); owner-pending items listed as pending, never passed; release stays on HOLD (OD-4, reaffirmed 2026-12-01)."

**Dependency and divergence**: Depends on MG-570 (its gate evidence verifier writes the CI verdict this gate reads).
Several aggregated features (MG-481, MG-511, MG-552..MG-570) are merged or being merged but not yet recorded in the
ledger at the time of writing; the gate reads the ledger as it is and reports them as pending, so it never waits for
them and never assumes their outcome. Builds on the MG-006 ledger, the MG-301 final reconciliation rules (pass
evidence, real-validation evidence kinds), the MG-551 performance gate manifest, the MG-570 gate evidence reports
and the MG-299 packaging review (owner decisions OD-1..OD-5).

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. The only owner blockers are
the existing ones (release hold OD-4, open OD-3, owner-only real validation); none is decided here.

- Q: How should a feature that is blocked by an owner decision (MG-010 withdrawn, MG-135 release candidate) affect its area? → A: It is a hold, not an engineering failure; an area whose only non-pass items are owner holds gets the status "hold" (licensing and distribution today), shown separately from no-go.
- Q: Should the committed report's freshness be a CTest that fails when stale? → A: No; CTest runs `verify` on the live repository and the negative self-test; the lead runs `write` once after the last gate (like the final reconciliation), and `check` is available on demand.
- Q: Which CI verdict counts when several are recorded? → A: The newest MG-570 gate evidence report (schema `midigenesis.gate-evidence`) anywhere under `.autonomy/evidence/`, by run timestamp; an unsuccessful verdict is a blocking finding; none recorded leaves CI pending. The hosted workflow's Qt version is reported as context (CI builds with Qt 6.8.3 while the native gates use Qt 6.11.1).
- Q: MG-551 passed its regression gate, yet its manifest lists blockers (no reference host, missed frame and input targets): is performance go? → A: No: the manifest blockers are blocking findings, so performance is no-go for any claim that the design targets are met; the recorded gate pass is shown alongside.
- Q: How are real runs that are still in progress elsewhere (MG-375 full comparison, MG-286 real arms) reported? → A: Only through the ledger as recorded on the checked revision: pending with their notes (owner-pending), never assumed done.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The owner sees, per area, whether the studio is ready and why (Priority: P1)

The owner (or the lead) runs one read-only check. It prints one row per readiness area (workspace and durability,
provider safety, performance, accessibility, fault suites, journeys, documentation, continuous integration,
licensing and distribution) with a status (go, pending, no-go), the features behind it, the evidence it verified
and the open findings that explain a no-go, plus one overall verdict.

**Why this priority**: The acceptance is "no distribution or quality claim without evidence"; one honest summary is
the point of the gate.

**Independent Test**: Run the check on a synthetic repository where every area's features pass with verified logs:
every area is go. Make one feature pending: its area becomes pending. Make one failed: its area becomes no-go.

**Acceptance Scenarios**:

1. **Given** an area whose features all pass with verified evidence and no blocking finding, **When** the check runs, **Then** the area is go.
2. **Given** an area with at least one feature still pending in the ledger, **When** the check runs, **Then** the area is pending and lists that feature.
3. **Given** an area with a failed or blocked feature or a blocking finding (performance gate blockers, a refused CI verdict), **When** the check runs, **Then** the area is no-go and names the cause.

---

### User Story 2 - Owner-pending real validation is never counted as passed (Priority: P1)

Real-validation sub-gates that only the owner can perform (clean Windows VM, Narrator walkthrough, speaker listening,
MIDI devices, power cut, the full real-model comparison) appear in a separate owner-pending list with the owner action,
for every area, and never make an area or the verdict look complete.

**Why this priority**: The lead brief: "owner-pending items must be listed as pending, never passed".

**Independent Test**: A synthetic real-validation sub-gate marked pass without real evidence is an integrity error;
one marked pending is listed as owner-pending with its note.

**Acceptance Scenarios**:

1. **Given** a pending owner sub-gate, **When** the check runs, **Then** it is listed as owner-pending with its note and counted in the owner-pending total, not in passes.
2. **Given** a sub-gate recorded as pass whose evidence is not a real evidence kind, or whose file is missing or changed, **When** the check runs, **Then** the check fails with an integrity error.

---

### User Story 3 - The release hold is explicit and cannot be overridden by the tool (Priority: P1)

Whatever the area statuses, the report states the release decision as HOLD (owner decision OD-4 of 2026-11-30,
reaffirmed 2026-12-01): no tag, no release, no publication. Engineering readiness "go" in every area still reads
"release: HOLD". A tag in the repository or a release candidate recorded as pass is an integrity error.

**Why this priority**: The acceptance names explicit release holds.

**Independent Test**: A synthetic repository with every area go still reports release HOLD; adding a tag fails the
check.

**Acceptance Scenarios**:

1. **Given** all areas go, **When** the check runs, **Then** the verdict says engineering go and release HOLD.
2. **Given** a git tag, **When** the check runs, **Then** it fails naming the tag.

---

### User Story 4 - A committed report that the final reconciliation and handoff can cite (Priority: P2)

The check can write its result as a JSON and a Markdown report in the release documentation folder, and can confirm
that the committed report matches the repository state.

**Independent Test**: write, then check reports OK; change the ledger, then check reports stale.

### Edge Cases

- Ledger missing or unreadable, or the performance manifest unreadable: the check stops with an input error (exit 2), it does not guess.
- An area names an ID that is not in the ledger: integrity error.
- A pass without a native Windows check, with a missing log or a log whose digest differs: integrity error (fake pass).
- No CI verdict recorded anywhere: the CI area is pending ("no recorded CI verdict"), never go.
- Several CI verdicts: the newest by run timestamp counts; older ones are not used.
- A feature recorded as blocked by owner decision (MG-010 withdrawn, MG-135 release candidate) is reported as a hold, not as an engineering failure.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST read only recorded evidence: the ledger, evidence logs and their digests, the MG-551 performance gate manifest, MG-570 gate evidence reports, the hosted CI workflow file and the packaging review. It MUST NOT build, run tests, contact a network service, create tags or releases, or edit the ledger.
- **FR-002**: It MUST define fixed readiness areas, each with its feature IDs and owner sub-gates: workspace and durability (MG-317..MG-356), provider safety and privacy (MG-357..MG-376, MG-566, MG-576), performance (MG-542..MG-551), accessibility (MG-537..MG-541, MG-568), fault suites (MG-558..MG-567), journeys (MG-466, MG-481, MG-511, MG-552..MG-557), documentation (MG-572..MG-578), continuous integration (MG-570) and licensing and distribution (MG-123, MG-133, MG-135, MG-299).
- **FR-003**: Per area it MUST report go only when every feature is pass with verified evidence and there is no blocking finding; pending when any feature is not yet recorded (or, for CI, no verdict is recorded); hold when the only non-pass items are owner holds (MG-010, MG-135); no-go when a feature is failed, blocked (other than an owner hold) or a blocking finding exists. Precedence: no-go, pending, hold, go.
- **FR-004**: Blocking findings MUST include the MG-551 manifest blockers and an unsuccessful newest MG-570 CI verdict; recorded notes of the area's features MUST be shown as context.
- **FR-005**: Owner-pending real-validation sub-gates of the area features MUST be listed separately with their notes; they MUST NOT count as passes or change a pending sub-gate into a pass.
- **FR-006**: A real-validation pass without real evidence, with missing or changed evidence, a pass without native check, logs or digest match, an unknown area ID, a git tag, or MG-135 recorded as pass MUST be integrity errors (exit 1).
- **FR-007**: The release decision MUST always be HOLD with OD-4 cited, independent of area statuses; licensing and distribution MUST list the open owner decisions (OD-3) and the decided ones (OD-1 written source offer via a repository issue, OD-2 VC++ runtime verified then shipped, OD-5 Qwen named as tested example) as recorded in the packaging review.
- **FR-008**: The overall engineering verdict MUST be go only when every area is go or hold, else pending or no-go (no-go wins), always followed by "release: HOLD".
- **FR-009**: Commands: verify (print, exit 0 unless integrity error), write (JSON + Markdown report) and check (committed report equals a recomputation). Missing input exits 2.
- **FR-010**: The report MUST make no musical-quality or usability claim and say so.

### Key Entities

- **Area**: name, feature IDs, owner sub-gate IDs, status, verified passes, pending features, failed features, findings, owner-pending items.
- **Finding**: source (performance manifest, CI verdict, feature note), text, blocking flag.
- **Owner-pending item**: feature ID, scope, state, note (owner action).
- **Readiness report**: ledger timestamp, areas, overall verdict, release decision, owner decisions, integrity errors.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the live repository the check prints a status (go, pending, hold or no-go) for all 9 areas, lists every pending owner sub-gate of the area features, and reports release HOLD.
- **SC-002**: The negative self-test detects each planted defect class (fake pass, changed log, mock real pass, unknown ID, tag, MG-135 pass, missing input) with 0 misses.
- **SC-003**: An all-go synthetic repository still reports release HOLD (0 cases where the tool states a release is authorized).
- **SC-004**: 0 owner-pending items appear as passed in any output.

## Assumptions

- Area membership follows the autocreator.md section 8 phases plus the lead's list; it is a documented, reversible default.
- OD-4 hold is reaffirmed by the owner on 2026-12-01 (lead message); only the owner can lift it, outside this tool.
- Feature notes are context, not findings that change a status, except the manifest blockers and CI verdict named in FR-004.
- Automated evidence is not user research; nothing here is a listening or usability result.
