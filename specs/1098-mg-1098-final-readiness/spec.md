# Feature Specification: Final readiness (phase 7)

**Feature Branch**: `specs/r8-next2` (doc-only Spec Kit branch; spec folder `specs/1098-mg-1098-final-readiness`, the
ledger `spec_path`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1098 (Round 8, handle F41-D, group G22, wave 5, start X06). Plan entry "MG-1098 — F41-D" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; planning note
`docs/lab/engineering/rounds/round8/planning/F41-qualification-integration-readiness.md` §3 items 6-7 and §9 (F41-D).
Scope: "final readiness (7): drift/lineage reuse, signoffs, owner decision, research protocol handoff". Acceptance:
R8F45-AC01 (branch drift; shared R8F04-AC01, delivered by MG-1002's integration review), R8F45-AC02 (spec lineage;
shared R8F02-AC04, delivered by MG-1003's spec-history verify), R8F45-AC06 (research handoff of the USD 400 protocol
only), R8F42-AC03 (independent science review). Predecessors: MG-1002, MG-1097, and MG-1100 (later-id ordering: the
final documents are written before final readiness). Files: release-readiness data; shared S1 (`tests/governance/r8/`).

## Clarifications

### Session 2026-12-11

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Under which checklist kinds are the integration review and the spec-lineage verify bound, given that checklist
  version 1 has no kind of their own? → A: The spec-lineage verify is the `trace_report` of the authority area; the
  integration review log is bound with the final gate manifest as files of the integration area's `gate_manifest`
  record (engineering recorder), whose status is the worse of the two. No kind is added.
- Q: Which pin does the integration review use? → A: The pin recorded in MG-1002's review file for the merge into main
  (the main commit the candidate was cut from); a missing pin makes the review refuse and the row `not_run`.
- Q: Where are the readiness record and the handoff package kept? → A: In the gitignored
  `.autonomy/evidence/MG-1098/<candidate-sha>/`, outside the candidate tree; the handoff package is also given to
  research as a file, never pushed to a public place.
- Q: Which roles sign which areas? → A: PM and QA sign `review_signoff` on authority, scoped_safety, speed_readability,
  documentation and integration (at least one of them per area, as the checklist allows); research signs
  `research_signoff` on independent_science and may sign `review_signoff`; the owner signs only the merge
  authorization.
- Q: What exactly is forbidden in the handoff package? → A: Any field (key) whose name contains result, outcome,
  score, response, transcript, tokens, cost, spend or usd, case-insensitive; values such as command names are not
  matched, so a listed `score` command stays allowed.

## User Scenarios & Testing *(mandatory)*

The users are: the PM and QA, who assemble the final readiness record for the exact merge candidate; research, who
alone signs the independent-science row and receives the protocol handoff; and the owner, who alone decides the merge.

### User Story 1 - Drift and lineage evidence on the exact candidate (Priority: P1)

On the final candidate, the integration review (branch drift against the pin, allowed paths, authorized cherry-picks)
and the spec-lineage verification (every cited spec record resolves at its cited commit) are run and bound as
evidence for the integration and authority areas of the release checklist. Their result decides those rows; final
readiness adds no drift or lineage logic of its own.

**Why this priority**: a merge candidate with unexplained drift or broken spec citations cannot be called ready; the
checks exist already and must be reused, not re-implemented.

**Independent Test**: on a planted repository, a clean review and verify bind as passes; a drifted candidate and a
broken citation each make their area `blocker`.

**Acceptance Scenarios**:

1. **Given** an integration review ending `integration review: OK` on the candidate, **When** bound with the gate
   manifest, **Then** the integration area's `gate_manifest` record includes the review log as a pass for that SHA.
2. **Given** a review ending `BLOCKED` (drift or a path outside the allowed list), **When** bound, **Then** the
   integration area is `blocker` with the review's reason.
3. **Given** a spec-lineage verify that reports an unresolved citation, **When** bound, **Then** the authority area is
   `blocker` naming the feature.
4. **Given** review output from an older candidate, **When** evaluated, **Then** it is stale.

---

### User Story 2 - Signoffs and the owner's merge decision (Priority: P1)

Signoffs from the PM, QA and research are recorded as review records for the exact candidate, and the owner's merge
decision is recorded as an owner authorization. The checklist decision says "authorized: merge" only when every
blocking area is complete and the owner authorization names this candidate; otherwise HOLD. Nothing merges
automatically.

**Why this priority**: R8F45-AC05 (owner authorization blocks a merge) is enforced by MG-1051's decision rule; final
readiness supplies the real records and proves the rule on the real candidate.

**Independent Test**: planted sets with all signoffs but no owner record, and with an owner record for a different
candidate, both give HOLD; the full set gives `authorized: merge`.

**Acceptance Scenarios**:

1. **Given** every area complete and no owner record, **When** evaluated with the merge action, **Then** HOLD and a
   non-zero exit.
2. **Given** an owner record naming another candidate, **When** evaluated, **Then** HOLD.
3. **Given** a research signoff recorded by engineering, **When** evaluated, **Then** it is rejected (wrong recorder).
4. **Given** any source change after the signoffs, **When** re-evaluated, **Then** every signoff for the old SHA is
   stale and readiness reopens.

---

### User Story 3 - Independent science review and protocol handoff (Priority: P2)

Research reviews the science evidence on the candidate and records its own signoff for the independent-science row
(R8F42-AC03); engineering cannot mark it. Engineering hands research the USD 400 study protocol readiness package:
which binaries and kit commands the protocol will use on the candidate, their digests and the readiness checks, with
no provider call, no study run and no outcome data (R8F45-AC06).

**Why this priority**: the next study's credibility depends on separation of roles and on no outcomes leaking into
readiness.

**Independent Test**: the handoff package passes a content check (no result, score, provider response or spend
fields; no outbound call during its creation); a planted package with an outcome field fails.

**Acceptance Scenarios**:

1. **Given** the handoff package, **When** checked, **Then** it lists the candidate SHA, the binaries and commands with
   digests, and readiness check results only.
2. **Given** a package containing any outcome, score or spend figure, **When** checked, **Then** it is refused.
3. **Given** no research signoff, **When** evaluated, **Then** independent_science is `not_run` and the verdict is not
   complete.

### Edge Cases

- MG-1100's final documents change after the documentation check: the documentation row is stale and readiness
  reopens.
- The pin used by the integration review is missing: the review refuses and the integration row is `not_run`.
- Research declines to sign: `blocker` with research's reason; engineering cannot override.
- The owner authorizes a tag but not a merge: the tag authorization never authorizes a merge (MG-1051 rule).
- Three CI runs exist but one is from another SHA: the tests/build row is stale.
- A known-flaky test passed only on rerun in the final gate: the tests/build row is `passed_on_rerun`, not complete.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Final readiness MUST use the MG-1051 checklist, binder and evaluation unchanged, adding records only.
- **FR-002**: The MG-1002 integration review MUST be run on the exact candidate against the pin in its review file
  and bound as a file of the integration area's `gate_manifest` record (status = worse of review and gate); `BLOCKED` MUST give `blocker` with its reason.
- **FR-003**: The MG-1003 spec-history verify MUST be run on the exact candidate and bound as the authority area's
  `trace_report`;
  any unresolved citation MUST give `blocker` naming the feature.
- **FR-004**: The full gate manifest and the three CI runs (Windows, Linux, macOS) for the exact candidate MUST be
  bound under tests/build and integration; any from another SHA MUST be stale; a rerun-only pass MUST be
  `passed_on_rerun`.
- **FR-005**: Signoffs from PM, QA and research MUST be bound as `review_signoff` (and research's as
  `research_signoff`) records with their own recorder, at least one per area that requires a signoff; a signoff
  bound under another recorder MUST be rejected.
- **FR-006**: The independent-science row MUST be filled only by a research-recorded signoff.
- **FR-007**: The owner's merge decision MUST be an owner authorization record naming the action merge and the exact
  candidate, with the owner's words and time; without it the decision MUST be HOLD and no merge happens automatically.
- **FR-008**: A readiness record, kept with the handoff package in `.autonomy/evidence/MG-1098/<candidate-sha>/`, MUST
  list, for the candidate, every area status, the bound evidence, the decision and
  the reopen list after any source change.
- **FR-009**: A protocol handoff package MUST contain only the candidate SHA, the binaries and kit commands the
  USD 400 protocol will use with their digests, and readiness check results; it MUST contain no provider call, no
  outcome, score or spend figure, and its creation MUST make no outbound connection.
- **FR-010**: A content check MUST refuse, case-insensitively, a handoff package with any field (key) whose name
  contains result, outcome, score, response, transcript, tokens, cost, spend or usd; command names listed as values
  (for example a `score` command) are allowed.
- **FR-011**: Planted sets in S1 MUST cover: drifted candidate, path outside the allowed list, broken citation, stale
  review, missing owner record, owner record for another SHA, research signoff by the wrong recorder, rerun-only gate,
  CI from another SHA, and a handoff package with an outcome; each with a hand-written expected result.
- **FR-012**: This feature MUST NOT change the integration review, the spec-history commands or the checklist;
  changes to those go to their owning features. It MUST NOT merge, tag or push anything; the merge after
  `authorized: merge` stays a separate lead action.

### Key Entities

- **Readiness record**: candidate SHA, per-area status and evidence, decision, reopen list.
- **Signoff record**: role (pm, qa, research, owner), area, candidate, verdict, words and time.
- **Owner merge authorization**: action merge, candidate, owner's words and time (MG-1051 format).
- **Protocol handoff package**: candidate SHA, binaries and commands with digests, readiness check results.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted sets give their hand-written expected result.
- **SC-002**: 0 merges are authorized without an owner record for the exact candidate.
- **SC-003**: The independent-science row is filled by research in 100% of complete readiness records.
- **SC-004**: 0 outcome, score or spend values appear in the handoff package.
- **SC-005**: Every row of the readiness record refers to the exact candidate SHA.

## Assumptions

- Start X06: final readiness runs only after the X06 closeout, on the qualified candidate after MG-1097 and the final
  documents of MG-1100.
- The USD 400 protocol itself is research's; engineering only checks readiness of what it will run.
- MG-1002 and MG-1003 outputs are stable machine-readable lines as specified in their contracts.
- Recorders are declared, not authenticated (MG-1051 note); the owner record carries the owner's words verbatim.
