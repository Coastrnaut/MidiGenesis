# Feature Specification: MG-2382 Extends MG-221 Composer session UI

**Feature Branch**: `feat/r7-g114-studio-window` (spec directory `2382-mg-2382-extends-mg-221-composer-session-ui`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: "MG-2382 Extends MG-221 Composer session UI. Rule-8 addition to the passed MG-221. Source R8-109 (CX015-0118:
compare planned intent with accepted event diffs at the target region across tools on/off; identical events disprove
counting tool activity as improved music). AC-1: compare tool on/off region event diff @ experiment-report
(backlog.r8_109.ac01, planted). AC-2: the staged-plan assertion observes all of the panel's contracts, not one of several
(R-IDEA-6163). AC-3: cancel after changes were staged: the already staged changes stay pending and no next role runs
(R-IDEA-6164)."

**Design basis**: MG-221 composer session panel (plan, role decisions, tool calls, proposed edits, costs, cancellation,
accept/reject) over the MG-218 coordinator; MG-374/MG-375 per-role tools and the plan-only versus tool-use measurement
(tools can be switched off per role); MG-202 composition state (one undo step per approval).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: How are tools switched off for the second arm? → A: Through the session's tool-use switch (the MG-1593 "tools off"
  arm: no tool definitions, one turn per role); the first arm leaves it on (the default). Both arms run the same MGL plan
  through an in-process mock provider (a protocol test, never a real model, nothing sent over a network) that calls a
  musical tool whenever tools are offered, so the arms differ in tool use and the check proves it (amended 2026-12-22 after
  review: tools are installed only with a provider, so two offline runs were one run twice).
- Q: Which change is "accepted" in each arm? → A: The first staged proposal in table order that changes notes (a staged
  change of another kind, such as a lock or a label, leaves no event to compare), approved through the panel; the
  compared result is the score after that one approval.
- Q: When are two accepted changes event-identical? → A: When the sorted lists of notes (track name, pitch, start,
  length, velocity) inside the union bar range are equal in both results; notes outside the range are ignored.
- Q: How are the checks registered? → A: backlog.r8_109.ac01..ac03 with ac01_planted, ac02_planted and ac03_planted, slots
  of one Qt test, offscreen, 600 s timeout.

## Gap found in MG-221's passed behaviour

- A session run with role tools on and the same run with tools off are never compared on the music they change. The
  panel shows tool calls, so tool activity can be read as an improvement even when the accepted change is the same.
- The staged-plan journey asserts one of the panel's contracts (the proposals table row count) and not the others that
  describe the same staged plan (status text, plan label, run log, document untouched, undo state).
- The cancellation journey cancels while the lead plan waits; nothing asserts that changes already staged before a
  cancel stay pending (not applied, not dropped) and can still be decided, and that no next role runs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tools on versus off, compared on the music (Priority: P1)

A researcher runs the same composer session twice from the same plan, once with role tools on and once with them off,
accepts the first staged change of each and reads one comparison: the bars the change touched, the events added and
removed in each run inside those bars, and whether the two accepted changes are identical. Identical events give the
verdict that tool activity did not change the music there.

**Independent Test**: The session from the MG-221 fixture plan through the tool-calling mock, tools on and tools off (tool use
differs: tools offered and a tool called only with tools on), first staged change
accepted in each; the comparison report.

**Acceptance Scenarios**:

1. **Given** two runs whose accepted changes are event-identical, **When** compared, **Then** the report names the bar
   range, the counts of added and removed events per run, "identical: yes" and the verdict "Tool use changed no event
   in bars A-B; tool activity is not counted as an improvement."
2. **Given** two accepted changes that differ (a planted one-note edit in the tools-on result), **When** compared,
   **Then** "identical: no" and the differing events are listed (pitch, start, length, track), at most 20 lines.
3. **Given** the comparison, **Then** nothing is written to the song, the session or the workspace.
4. **Planted**: with MG-221's passed behaviour (tool calls counted, no event comparison) the oracle that requires the
   identical-events verdict fails.

### User Story 2 - The staged plan is asserted through every panel contract (Priority: P2)

After a plan session stages its changes, the panel's status text says changes wait for approval, the proposals table
lists every staged proposal with role and status, the plan label names the roles, the run log names each role that ran,
the document is unchanged and there is nothing to undo.

**Acceptance Scenarios**:

1. **Given** the completed plan session, **Then** all six contracts hold together; **When** any one is planted wrong,
   **Then** the check names that contract.

### User Story 3 - Staged changes stay pending after cancel (Priority: P1)

The person cancels a session after changes were staged. The staged changes are not applied and not dropped: they stay
listed as waiting, can still be approved or rejected, and no further role runs.

**Acceptance Scenarios**:

1. **Given** a session with staged changes, **When** Cancel is pressed, **Then** the status says "Cancelled: no further
   role runs. Staged changes stay pending until you approve or reject them.", every staged proposal keeps its status,
   the document is unchanged and the run log gains no role.
2. **Given** the cancelled session, **When** a staged change is approved, **Then** it is applied as one undo step.
3. **Planted**: a cancel that drops staged changes (every staged proposal rejected) fails the pending oracle.

### Edge Cases

- No staged change in one of the runs: the report says which run staged nothing; no verdict.
- The report always names each arm's own changed bars beside the compared union range.
- Accepted changes that touch different bar ranges: the union range is compared and both ranges are named.
- Cancel while roles are still to run: the provider request of the last provider role (the independent critic) is held
  until Cancel is pressed; the roles after it never run, nothing is sent after the cancel, nothing is applied and the
  status claims no staged changes. The coordinator stages role proposals only at its review step, so nothing is staged
  yet at that point; staged changes staying pending and decidable is the idle cancel of US3 (the in-flight request
  itself is MG-832's).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A comparison of two accepted changes over one base MUST report the touched bar range, added/removed event
  counts per run inside it, whether the changes are event-identical, and the verdict text when identical.
- **FR-002**: Differences MUST be listed as events (track, pitch, start, length, velocity), at most 20 lines, then a count
  of the rest.
- **FR-003**: The comparison MUST be read only and work offline without a provider.
- **FR-004**: The staged-plan check MUST assert the six panel contracts of Story 2 together.
- **FR-005**: After cancel, staged proposals MUST keep their status, the document stays unchanged, no role runs, and a
  staged proposal can still be approved.
- **FR-006**: Each acceptance criterion MUST have a planted variant that MG-221's passed behaviour (or a planted wrong
  contract) fails.

### Key Entities

- **Tool arm comparison**: base song, accepted result with tools on, accepted result with tools off, bar range, event
  lists, identical flag, verdict.

## Success Criteria *(mandatory)*

- **SC-001**: For the fixture plan, the report states identical or not with the range and counts in 1 run of each arm.
- **SC-002**: 6 of 6 staged-plan contracts asserted; each planted wrong contract is named.
- **SC-003**: After cancel, 100 % of staged proposals keep their status and 0 roles run.
- **SC-004**: 3 of 3 planted variants fail as expected.

## Assumptions

- The coordinator and the mock provider are deterministic, so the two arms differ only in the tool setting; the check
  asserts that they differ in tool use before comparing their events.
- "Experiment report" is the comparison text printed by the check and returned by the comparison; no new CLI command or
  file is added (a research lane may call the same function later). No stored format changes: stored projects and
  sessions replay unchanged.
