# Feature Specification: Candidate store, theme clone and person-only promotion wired into the studio and MCP

**Feature Branch**: `feat/proof-d-specs` (implementation: `feat/mg-3588-3592-proof-d`)

**Created**: 2026-12-14

**Status**: Draft

**Input**: Proof D, part 3. Work deferred to step D by two amendments:
`specs/3578-mg-3578-candidate-records/amendments/001.md` item 4 ("Wiring the store into the studio and MCP") and
`specs/3577-mg-3577-generate-tools-stage-proposals/amendments/001.md` item 3 ("Wiring the theme clone into the product";
"The narrowing of merge, promotion and autonomy"). The PM's proof A note (STEER.md on steer/codex, 2026-12-14 01:50)
records it as "Wiring the CandidateStore and channel plan into the product is deferred to D by amendment"; Codex
(01:13) asks to "carry missing Studio wiring into D explicitly". Rules: Codex d40c4f92a section 1 ("Keep, edit or
discard by candidate hash. Record parent IDs, tool/version, parameters, seed, AI changes and approval. Apply those exact
events once ... Require one approved child and exact undo"; "Engines work on copies").

## What the code does today

- MG-3578/3579 provide a Qt-free candidate store: keep, edit, discard, reserve, confirm, release, undo, adopt, each with
  named refusals. Nothing in the product uses it.
- Use variant (MG-3576) builds a scoped adoption proposal and approves it directly through the document, with its own
  `variant.*` refusals; no candidate record is kept.
- The MCP candidate tools (`candidate.create`, `candidate.list`, `candidate.discard`) use the older MG-363 storage, which
  does not carry the MG-3578 record (base token, base and result hashes, scope, added and removed notes, approval).
- MG-3577 adds the theme clone (`<theme>_<track>_<section>`) as a library function; no tool or studio action calls it.
- Autonomy refuses to promote; the stdio MCP server keeps merge and promote open only with `--grant-merge`.

## Clarifications

### Session 2026-12-14

Answered with the recommended option (autonomous run; reversible lead defaults).

- Q: Where are the new candidate records saved: a second store, or the existing workspace candidate storage? → A: The existing MG-363 workspace candidate storage (the one durable store), with the MG-3578 record added as a versioned record (`mg.candidate/2`); `mg.candidate/1` records still read and are listed as legacy. No second store.
- Q: Does MCP gain a tool that applies a candidate to the song? → A: No. MCP keeps create, list and discard; applying is the person's action in the studio (or the existing merge path when the person started the server with `--grant-merge`). The MCP tool count is unchanged.
- Q: Is the theme clone made automatically or by an explicit action? → A: Automatically, when a motif edit is scoped to one cell of a shared theme; the clone is part of the candidate's result (not the song) and the preview says "theme cloned for <track>/<section>".
- Q: What do autonomous runs leave behind? → A: Each kept step is a candidate on the run's draft branch; the main branch is unchanged until the person promotes; promotion records the person as approver (existing refusal `orch.auto.promotion_refused` stays).


## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every proposed change is a stored candidate the person applies (Priority: P1)

Any change proposed by an AI verb (MG-3589), Use variant, a generate tool or an autonomous run is kept as a candidate
with its full record. The person sees the candidates of the current song, applies one, discards others, and undoes an
applied one exactly.

**Why this priority**: It is the mechanism behind "only the person approves a change to the active take".

**Independent Test**: Keep two sibling candidates for one song, apply one, try the other, undo, apply the other.

**Acceptance Scenarios**:

1. **Given** a proposal from any source, **When** it is staged, **Then** a candidate exists whose record names the parent
   version, the tool and version, the parameters, the seed, the base token, the base and result hashes, the scope and the
   added and removed notes.
2. **Given** a candidate, **When** the person applies it, **Then** the store reserves it, the workspace commits the exact
   stored result as one version with the person's approval, and the store confirms; if the commit fails the store
   releases it and the song is unchanged.
3. **Given** one applied child of a parent, **When** a sibling is applied, **Then** `candidate.sibling_approved`; after
   Undo of the first, the sibling can be applied.
4. **Given** a candidate whose stored result was changed on disk, **When** it is applied, **Then** `candidate.altered`.
5. **Given** the song changed after the candidate was made, **When** it is applied, **Then** `candidate.stale`.
6. **Given** a saved project with unapplied candidates, **When** it is reopened, **Then** the candidates are listed with
   the same ids and none is applied automatically.

---

### User Story 2 - Use variant goes through the store (Priority: P1)

Use variant keeps the variant's adoption as a candidate and applies it like any other; its existing refusals stay.

**Why this priority**: Use variant is today the one direct path from an engine's whole composition to the song.

**Independent Test**: Make variations, edit by hand, use a variant; then make variations and use one without an edit.

**Acceptance Scenarios**:

1. **Given** variations made on the current version, **When** Use variant is chosen, **Then** one candidate is kept with
   tool `variant.use` and applied through US1, and only the notes of the parts the variant changed are taken.
2. **Given** a hand edit after the variations, **When** Use variant is chosen, **Then** `variant.stale` is shown as today
   and no candidate is applied.

---

### User Story 3 - MCP candidate tools carry the full record (Priority: P1)

An MCP client (Claude Code over stdio, or a role tool loop) creates, lists and discards candidates through the same
store. It cannot apply, merge or promote unless the person started the server with `--grant-merge`.

**Independent Test**: Stdio MCP session: create, list, discard; then call apply, merge and promote with and without the
grant.

**Why this priority**: MCP is the second route by which AI material reaches a project.

**Acceptance Scenarios**:

1. **Given** an MCP session, **When** `candidate.create` returns, **Then** the reply holds the candidate id (record hash)
   and the record fields of US1 scenario 1.
2. **Given** a candidate, **When** `candidate.list` is called, **Then** it is listed with its record and approval state.
3. **Given** a reserved or approved candidate, **When** `candidate.discard` is called, **Then** `candidate.approved`.
4. **Given** an AI caller without the grant, **When** merge or promote is called, **Then**
   `mcp.tool.host_control_closed` and the song is unchanged; MCP has no tool that applies a candidate to the song.

---

### User Story 4 - Edit one cell of a shared theme (Priority: P2)

The person (or an AI verb) asks to change the lead's motif in the chorus only, where the theme is shared with the pad and
other sections. The theme is cloned for that cell first, and the change is staged as a candidate.

**Why this priority**: Without the clone, a motif change retiles every occurrence and the candidate would be refused as
out of scope.

**Independent Test**: A song with one theme used by two tracks in two sections; edit one cell; check every other cell.

**Acceptance Scenarios**:

1. **Given** a shared theme, **When** a motif edit is requested for one cell, **Then** the clone is made, the edit is
   staged as a candidate, and every other consumer's notes are unchanged in the candidate's result.
2. **Given** a cell that plays the theme through a phrase, **When** the edit is requested, **Then**
   `mgl.clone.via_phrase` is shown and nothing is staged.

---

### User Story 5 - Promotion and merge stay with the person (Priority: P1)

Autonomous runs work on a draft branch and stage candidates; promotion of a draft and merge into the main branch happen
only by the person's action.

**Independent Test**: An autonomous run that tries to promote and to apply a candidate; a person who promotes.

**Why this priority**: The amendment narrowing must be visible in product paths, not only in the tool registry.

**Acceptance Scenarios**:

1. **Given** an autonomous run, **When** it finishes, **Then** its changes are candidates or draft-branch versions, and
   the main branch is unchanged.
2. **Given** a resumed autonomous run, **When** it tries to apply a candidate whose base moved or which was applied,
   **Then** `candidate.stale` or `candidate.applied`.
3. **Given** a draft branch, **When** the person promotes it, **Then** the promotion is recorded with the person as the
   approver.

### Edge Cases

- Two studio windows on one project: a candidate applied in one is `candidate.applied` or `candidate.stale` in the other.
- A candidate whose parent version was deleted by undo history pruning: listed as `candidate.orphan` and cannot be applied.
- Candidate records hold no credentials, prompts or transcripts (parameters are filtered as in MG-3578).
- The studio stops between the commit and the confirmation: on reopen FR-014 decides; nothing is applied again.
- A store rebuilt from saved records refuses an approved record whose result hash does not match (`candidate.altered`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every change proposed by an AI verb, Use variant, a generate tool or an autonomous run MUST be kept in the
  candidate store before it can reach the song; no such path may write the song directly.
- **FR-002**: Applying a candidate MUST run reserve, one workspace commit of the exact stored result with the person's
  approval, then confirm; a failed commit MUST release the reservation and leave the song unchanged.
- **FR-003**: Undo of an applied candidate MUST restore the exact base and clear the approval (MG-3579 FR-007).
- **FR-004**: Candidate records MUST be saved with the project and restored on reopen with the same ids; none is applied
  on reopen; the portable archive includes them.
- **FR-005**: The studio MUST list the song's candidates (id, source, tool, scope, approval state) and offer Apply,
  Discard and Undo; Apply MUST show the candidate's diff first.
- **FR-006**: Use variant MUST keep its adoption as a candidate with tool `variant.use` and apply it through FR-002; its
  `variant.*` refusals are unchanged.
- **FR-007**: The MCP tools `candidate.create`, `candidate.list` and `candidate.discard` MUST use this store and return the
  full record; their names and existing arguments are unchanged.
- **FR-008**: AI callers (role tool loops and the stdio MCP server) MUST NOT apply, merge or promote; the person's own
  calls and a server started with `--grant-merge` keep merge and promote.
- **FR-009**: A motif edit on one cell of a shared theme MUST clone the theme for that cell before the edit; the
  MG-3577 clone refusals are shown as named codes and stage nothing.
- **FR-010**: Autonomous runs MUST stage candidates or draft-branch versions only; promotion and merge into the main
  branch MUST require the person's action and be recorded with the person as approver.
- **FR-012**: Candidate records MUST be saved in the existing workspace candidate storage as `mg.candidate/2`; no second
  store is added.
- **FR-013**: A motif edit scoped to one cell of a shared theme MUST clone the theme inside the candidate's result
  automatically and name the clone in the preview; the song is unchanged until Apply.
- **FR-014**: Reservations MUST NOT be saved. On reopen after a stop between the commit and the confirmation, a
  candidate is recorded as approved only when the head version's score hash equals its result hash and the version's
  change label names its id; otherwise it stays unapproved and is never applied automatically.
- **FR-011**: Existing projects without candidate records MUST open unchanged; the older MG-363 candidates MUST still be
  listed (read-only, marked "legacy").

### Key Entities

- **Candidate**: the MG-3578 record plus its base and result, its source (verb, variant, tool, autonomy) and approval.
- **Candidate list**: per song, ordered by creation time.
- **Theme cell**: track, section, theme; clone name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 product paths that change the song from AI or engine material without a stored candidate and the person's
  Apply (checked by the refusal suite and a registry check).
- **SC-002**: 100% of applied candidates restore the base hash on Undo.
- **SC-003**: 100% of candidates survive save and reopen with identical ids and records.
- **SC-004**: 0 changed notes outside the edited cell after a shared-theme edit.
- **SC-005**: Existing project fixtures open with 0 differences.

## Assumptions

- The store's rules are MG-3578/3579's; this feature adds persistence, product callers and views, not new rules beyond the
  named `candidate.orphan` listing state.
- The MG-363 storage stays for old projects; new candidates use the MG-3578 record.
