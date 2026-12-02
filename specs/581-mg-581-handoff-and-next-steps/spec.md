# Feature Specification: MG-581 Handoff and next steps

**Feature Branch**: `581-mg-581-handoff-and-next-steps`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-581 Handoff and next steps: Write release research-preview status, known limitations, exact resume command and future backlog. Acceptance: No active tasks lost; new one-shot and current checkpoint validated. Lead brief: collect limitations from every Round 3 feature's evidence and divergence notes (CI Qt 6.8 vs 6.11, MG-551 performance misses, MG-568 open accessibility findings, undocked panels), exact resume command, future backlog, a checkpoint under .autonomy/checkpoints/; no active task may be lost."

**Dependency and divergence**: Depends on MG-580. Written while 39 Round 3 features (including MG-571, MG-579..MG-581
themselves, merged-but-unrecorded fault, journey and documentation features) are pending in the ledger and while the
real-provider runs (MG-375 full comparison, MG-286 real arms) are in progress elsewhere; the handoff lists them as open
and the checker reads the ledger live, so later records shrink the open list without editing the handoff.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No new owner blocker.

- Q: Where does the handoff live? → A: `docs/round3/handoff.md` (Round 3 documents live in docs/round3), linked from the README status table and the packaging document; the checkpoint is `.autonomy/checkpoints/2026-12-01-01.md` (the existing naming `YYYY-MM-DD-NN.md`; the last one is 2026-11-30-06).
- Q: How is "no active task lost" checked when the ledger keeps changing? → A: The checker reads the ledger live: every not-pass feature and every pending/blocked owner sub-gate must be named in the handoff; IDs named as open that have since passed are reported as information only, so later lead records never break the check.
- Q: What counts as "the exact resume command"? → A: A fenced PowerShell block in the handoff (and repeated in the checkpoint) with the repository synchronisation and verification commands (`git pull --ff-only origin main`, `python scripts/ledger.py validate`, `python -I scripts/final_reconcile.py verify`, `python -I scripts/release_readiness.py verify`, `python -I scripts/handoff_check.py`), followed by the one-shot prompt text to paste into the next session.
- Q: Should the checker require the checkpoint to be the newest one? → A: Yes, by file name order under `.autonomy/checkpoints/`; it must link `docs/round3/handoff.md`, contain the resume block's first command and a "Next action" line.
- Q: Which limitation topics are mandatory? → A: CI Qt version and verdict, performance targets, accessibility findings, undocked panels, package contents, owner-only validation, real-provider runs in progress; each row must cite an evidence path that exists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new session resumes exactly where Round 3 stopped (Priority: P1)

The owner (or a new agent session) opens one handoff document and one checkpoint and finds: the research-preview
status, the exact commands to resume (synchronise, verify ledger and reconciliation, continue the open features), a
one-shot prompt for the next session, and every open feature and owner action.

**Why this priority**: The acceptance is "no active tasks lost; new one-shot and current checkpoint validated".

**Independent Test**: a checker compares the handoff with the ledger: every feature not yet passed and every pending
owner sub-gate must be named; a missing one fails.

**Acceptance Scenarios**:

1. **Given** a ledger feature that is not pass, **When** it is absent from the handoff's open work, **Then** the check fails naming it.
2. **Given** a pending real-validation sub-gate, **When** it is absent from the owner actions, **Then** the check fails.
3. **Given** the newest checkpoint, **When** it lacks the resume command, the handoff link or a next action, **Then** the check fails.

---

### User Story 2 - Known limitations are stated with evidence (Priority: P1)

The handoff lists the known limitations collected from the Round 3 evidence and divergence notes, each with the
evidence path that records it: hosted CI on Qt 6.8.3 while native gates use Qt 6.11.1 (and the failing CI verdict);
MG-551 performance targets missed on the development host; MG-568 open keyboard-journey findings and MG-541 automated
scan errors; undocked comparison and review panels; the package not including the workspace CLI and MCP server;
owner-only real validation pending; performance measured on a loaded, non-reference host.

**Independent Test**: each limitation row names an existing evidence file; a row with a missing path fails; the
required limitation topics must all be present.

---

### User Story 3 - A future backlog the owner can act on (Priority: P2)

The handoff lists the next work in priority order (finish unrecorded gates, fix CI, close open accessibility findings,
dock the panels, performance work, package the CLI/MCP, owner validations, release decision), each pointing to the IDs
or evidence it comes from.

### Edge Cases

- A feature recorded as pass after the handoff was written: still listed, reported by the checker as "now passed" (information), never an error.
- An owner hold (MG-010 withdrawn, MG-135 release candidate) must be listed with its hold, not as open engineering work.
- No checkpoint newer than the handoff: the check fails (stale checkpoint).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A handoff document MUST state the research-preview status, the release hold (OD-4) and the source revision it was written on.
- **FR-002**: It MUST give the exact resume commands as a copyable block and a one-shot prompt for the next session; the prompt MUST contain no co-author or AI attribution text.
- **FR-003**: It MUST list every ledger feature that is not pass (open work), with owner holds marked as holds, and every pending or blocked real-validation sub-gate with its owner action.
- **FR-004**: It MUST list the known limitations named in User Story 2, each with an existing evidence path.
- **FR-005**: It MUST give a prioritised future backlog with traceable sources.
- **FR-006**: A new checkpoint under `.autonomy/checkpoints/` MUST record the state, link the handoff, contain the resume command and the next action, and be the newest checkpoint.
- **FR-007**: A checker with a negative self-test MUST enforce FR-001..FR-006 against the live ledger and be registered in CTest.

### Key Entities

- **Open item**: ID, name, ledger state, note (hold or next step).
- **Owner action**: ID, sub-gate scope, state, action.
- **Limitation**: topic, statement, evidence path.
- **Checkpoint**: date-sequenced Markdown file with state, next action, resume command, handoff link.

## Success Criteria *(mandatory)*

- **SC-001**: 0 not-passed ledger features and 0 pending owner sub-gates missing from the handoff.
- **SC-002**: 100% of limitation rows point to existing evidence; all required topics present.
- **SC-003**: The checkpoint is the newest one and passes its required-content check.
- **SC-004**: The negative self-test detects every planted defect class (0 misses).

## Assumptions

- The ledger is read live by the checker; the lead's later records do not require editing the handoff.
- The owner decisions reflected are those recorded in the ledger notes, the packaging review and `docs/round3/migration.md`, plus the lead's relayed 2026-12-01 decisions (30 USD real-run cap, REAPER installed, Qwen named, no participant study, release hold).
- Nothing in the handoff is a quality, usability or release claim.
