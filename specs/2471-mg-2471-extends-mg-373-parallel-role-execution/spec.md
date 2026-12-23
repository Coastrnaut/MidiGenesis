# Feature Specification: Transaction scope of concurrent edits from GUI, CLI, MCP and agents (MG-2471)

**Feature Branch**: `feat/r7-g136-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-373 Parallel role execution (passed). Ledger AC-1: "State the transaction scope and serialization for
concurrent edits from GUI, CLI, MCP and agents" (test `backlog.r8_198.ac01`).

## Input terms

- **Surface**: where an edit comes from. Four surfaces are named: `gui` (a person editing in the studio window), `cli`
  (a person or a script at the command line), `mcp` (an agent role calling the musical tools) and `agent_batch` (a
  parallel batch of role tasks, MG-373).
- **Transaction unit**: the smallest group of changes that is stored all together or not at all. For every surface it
  is one change request, or one ordered sequence of change requests submitted together; either is one write of the
  song's store.
- **Base version**: the version of the song an edit was prepared against, named by its revision token.
- **Head**: the latest version of a branch.
- **Stale edit**: an edit whose base version is no longer the head when it is written.
- **Transaction scope statement**: a short, machine-readable document (`mg.edit.transaction_scope/1`) that states, for
  each surface, the transaction unit, the serialization rule, which branches the surface may write, and what happens to
  a stale edit; plus the batch rule of a parallel batch.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: On which branch do the concurrent edits collide, given that agents may not write the main branch? → A: On one draft branch. The person (`gui`, `cli`) and agent (`mcp`) edits are prepared against the same head of one draft branch; the main-branch refusal for agents is checked separately.
- Q: Does a parallel batch (`agent_batch`) ever write an existing branch head? → A: No. Its single writer stores each result and the merged draft on new draft branches started from its base; its collision rule is the moved-base check: when the head of its base branch moved while it ran (for example a `gui` edit on main), no merged draft is written and every accepted result is kept as a candidate.
- Q: What does the `mcp` surface write as? → A: An agent actor `agent:<role>` committing an agent patch on a draft branch, the route the musical tools use for staged proposals.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edits from several places at once never mix or get lost silently (Priority: P1)

A musician edits bar 3 in the studio window while a script changes the tempo from the command line, an agent proposes a
bass change through the musical tools and a parallel batch of roles is working on the chorus. All four were prepared
against the same version of the song. Exactly one of the edits that reaches the store first is written; every other edit
is refused as stale with nothing stored, and its author is told so. Nothing is retried, merged or rebased behind anyone's
back. Each author can prepare the edit again against the new head.

**Why this priority**: this is AC-1; concurrent edits that silently overwrite or mix would lose musical work.

**Independent Test**: one editor per surface over one store; the `gui`, `cli` and `mcp` editors prepared against the same
draft head and started at the same moment from separate threads; a parallel batch whose base is moved by a `gui` edit.

**Acceptance Scenarios**:

1. **Given** three edits from `gui`, `cli` and `mcp` prepared against the same head of one draft branch, **When** they
   are written concurrently, **Then** exactly one is stored and the other two are refused as stale, and the number of
   stored versions grows by exactly one.
2. **Given** a refused edit, **When** its author prepares it again against the new head, **Then** it is stored.
3. **Given** an ordered sequence of two edits submitted together, **When** the second fails a check, **Then** neither is
   stored (the sequence is one transaction unit).
4. **Given** an agent (`mcp` or `agent_batch`), **When** it tries to write the main branch, **Then** it is refused and
   nothing is stored; it may write only draft branches.
5. **Given** a parallel batch whose base was moved by a `gui` edit while its workers ran, **When** the batch's single
   writer records the results, **Then** no merged draft is written for the old base, the batch reports that its base
   moved, and every accepted result is still kept as its own candidate.

---

### User Story 2 - The rules are written down where tools can read them (Priority: P1)

A developer or an agent wants to know what happens when edits collide. The studio core gives one statement of the
transaction scope for each surface, and a check proves that every claim in it is what the product really does.

**Why this priority**: the ask is to "state" the scope; a statement that is not checked would drift.

**Independent Test**: read the statement, then run the concurrent scenario of Story 1 and compare each claim with the
observed outcome.

**Acceptance Scenarios**:

1. **Given** the statement, **When** it is read, **Then** it names all four surfaces, and for each the transaction unit,
   the serialization rule, the branches it may write and the stale outcome code `ws.service.stale`.
2. **Given** the statement, **When** it is produced twice, **Then** the two documents are byte-identical.
3. **Given** a planted change that removes one claim or one surface from the statement, **When** the check runs,
   **Then** it fails naming the missing claim.

---

### Edge Cases

- Two edits with the same content prepared against the same base: the second is still stale (no content-based merge).
- An edit prepared against an older version that has since been restored to the same content: still stale (the token
  names a version, not content).
- A no-change edit: refused as no change, nothing stored, and it does not move the head.
- Edits on different branches do not conflict with each other (the stale rule is per branch).
- A batch with only analysis tasks writes no version, so a moved base does not affect it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core MUST provide the transaction scope statement `mg.edit.transaction_scope/1` listing the surfaces
  `gui`, `cli`, `mcp` and `agent_batch` in that order.
- **FR-002**: For each surface the statement MUST state: the actor it writes as (`user`, `user` from a command line,
  `agent:<role>`), the transaction unit (`change_request` or `change_sequence`), the serialization rule
  (`single_writer_head_recheck`), the branches it may write (`any` for people, `draft_only` for agents) and the stale
  outcome (`ws.service.stale`, nothing stored, `never_retried_or_rebased`).
- **FR-003**: The statement MUST state the batch rule: workers read one immutable snapshot, one writer records results in
  plan order, a moved head gives no merged draft (`base_moved`) and every accepted result is kept as a candidate.
- **FR-004**: The statement MUST be deterministic: the same build gives the same bytes.
- **FR-005**: Edits from the `gui`, `cli` and `mcp` surfaces prepared against the same head of one draft branch MUST
  serialize so that exactly one is stored; the others MUST be refused with `ws.service.stale` and store nothing. The
  `agent_batch` surface writes only new draft branches and follows FR-009.
- **FR-006**: A refused edit MUST NOT be retried or rebased by the product; prepared again against the new head it MUST
  be stored.
- **FR-007**: An ordered sequence submitted together MUST be stored completely or not at all.
- **FR-008**: An agent edit on the main branch MUST be refused with `ws.service.not_permitted` and nothing stored; this refusal comes before the stale check.
- **FR-009**: A parallel batch whose base moved MUST write no merged draft, MUST report the moved base and MUST keep every
  accepted result as its own candidate.
- **FR-010**: A check MUST prove FR-005..FR-009 on the real workspace service with one editor per surface, run
  concurrently, and MUST catch these planted faults: a second stored version from the same base (double commit or
  rebase), an agent commit on main, a merged draft over a moved base, and a statement with a claim or a surface removed.
- **FR-011**: Existing behaviour is unchanged: stored projects replay unchanged, parallel batch digests for the same
  inputs are unchanged, and no existing error code or stored field changes.
- **FR-012**: The feature makes no provider call, adds no shell, network or file tool, and adds no metric.

### Key Entities

- **Transaction scope statement**: schema, surfaces (name, actor, unit, serialization, writable branches, stale outcome),
  batch rule.
- **Concurrent edit outcome**: per surface, stored or refused with its code; the number of versions written.

## Success Criteria *(mandatory)*

- **SC-001**: In 20 concurrent repetitions of the three-surface scenario (`gui`, `cli`, `mcp`), every repetition stores exactly one version and
  refuses exactly two edits as stale.
- **SC-002**: Every claim in the statement is matched by an observed outcome in the check (100%).
- **SC-003**: All four planted faults are caught (4 of 4).
- **SC-004**: The MG-373 parallel batch check passes unchanged.

## Assumptions

- The four surfaces are driven in the check through the same workspace service the product uses (the studio window's
  document bridge, the command-line actor, an agent actor, the parallel batch); the studio window itself is not started
  (GUI parts belong to another slot).
- One store serves all editors, as one workspace file does for several processes; the reference in-memory store enforces
  one writer at a time like the on-disk store.
- No user-facing command is added; the statement is a core document that later surfaces may print.
