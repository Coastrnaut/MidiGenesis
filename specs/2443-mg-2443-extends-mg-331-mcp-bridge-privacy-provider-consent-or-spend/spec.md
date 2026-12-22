# Feature Specification: An assistant's merge never changes the person's song consent (extends MG-331)

**Feature Branch**: `feat/r7-g006-privacy` (spec folder `specs/2443-mg-2443-extends-mg-331-mcp-bridge-privacy-provider-consent-or-spend`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2443 (extends passed MG-331 MCP bridge; rule-8, source R8-170). AC-1: keep consent unchanged
after merge reopen @ consent-record (backlog.r8_170.ac01)." Started under owner decisions 311 and 323 (group R7-G006).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Does "consent unchanged" also cover provider grants in the same store? → A: Yes, through FR-002: the whole store file
  is byte-identical, so provider grants are covered too; the per-grant comparison covers the song grants.
- Q: Must the reopened song read its consent through the same entry point the CLI uses? → A: Yes: the grant is looked up
  by the shared store's song lookup in read-only mode (no legacy import), so the check cannot write while it reads.

## Context

MG-331 lets a local assistant read an open song and propose changes through the MCP song tools; MG-654 adds merge and
promote into the one branch the person named when starting the tool host. Separately, the person may have recorded a song
consent (scope mock or replay) for the song: it is kept in the per-user consent store and tied to the song by its project
id and a consent anchor stored with the song. Nothing yet shows that a merge the assistant carries out, followed by
closing and reopening the song, leaves that consent exactly as the person left it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Consent survives an assistant merge and a reopen (Priority: P1)

A musician recorded consent for the song (mock and replay). They start the assistant's tool host with permission to merge
into main. The assistant merges its idea branch into main. The musician closes the song and opens it again. Their consent
is exactly what they recorded: the same two grants, tied to the same song, with the same time and recorder, and the
consent store file has not changed by a single byte.

**Why this priority**: AC-1 of the ledger; consent is the person's decision and an assistant action must never change it.

**Independent Test**: record both consents on an in-memory song, merge through the MCP song tools under the merge grant,
reopen the song from the same storage, and compare the grants, the anchor and the store file bytes with those taken
before the merge.

**Acceptance Scenarios**:

1. **Given** recorded mock and replay consents, **When** the assistant merges under the grant and the song is reopened,
   **Then** both grants are found with the same project, anchor, scope, actor and recorded time, and the store file is
   byte-identical.
2. **Given** the same, **When** the assistant promotes a candidate instead of merging, **Then** the same holds.
3. **Given** a planted change of the song's consent anchor after the merge (the failure the check guards against),
   **When** the check runs, **Then** it fails.

---

### User Story 2 - The assistant has no consent tool (Priority: P2)

The assistant's tool list, with and without the merge grant, offers nothing that records, changes or revokes consent, and
arguments naming consent on the merge tools are refused with nothing written.

**Independent Test**: list the tools with and without the grant; call song.merge with an extra consent argument.

**Acceptance Scenarios**:

1. **Given** either grant state, **When** the tools are listed, **Then** no tool name contains "consent".
2. **Given** the grant, **When** song.merge is called with an extra field "consent", **Then** it is refused and main and the
   consent are unchanged.

### Edge Cases

- A refused merge (stale token, wrong target) also leaves the consent and the store file unchanged.
- A song without recorded consent stays without consent after the merge and reopen (no grant appears).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An assistant merge or promotion through the MCP song tools, followed by closing and reopening the song, MUST
  leave every recorded song consent unchanged: same project, anchor, scope, actor and recorded time; a refused merge
  (stale token or a branch other than the granted one) leaves it unchanged too.
- **FR-002**: The consent store file MUST be byte-identical before and after the merge and the reopen (song and provider
  grants alike); the reopened song's grants are read through the shared store's song lookup without import, so reading
  writes nothing.
- **FR-003**: The MCP song tools MUST offer no tool that records, changes or revokes consent, with or without the merge
  grant, and MUST refuse a "consent" argument on the merge tools with nothing written.
- **FR-004**: A song without consent MUST not gain any through a merge or reopen.
- **FR-005**: The check MUST use no provider and no network; the song lives in memory and the store in a fresh temporary
  folder named explicitly, never the person's own consent store.
- **FR-006**: CTest `backlog.r8_170.ac01` MUST check FR-001..FR-004 and catch the planted anchor change.

### Key Entities

- **Song consent grant**: scope (mock or replay), the song's project id and consent anchor, actor, recorded time, source.
- **Consent anchor**: a random, non-secret token kept with the song that ties a grant to that song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 grants (mock, replay) unchanged after a merge and after a promotion, each followed by a reopen.
- **SC-002**: 0 bytes of difference in the consent store file.
- **SC-003**: 0 tools named for consent; the planted anchor change is caught (1 of 1).

## Scope notes

- Ledger AC-2 (a candidate staged at the intended revision awaiting approval, the owner's edit kept) and AC-3 (the
  workspace MCP host with compose-draft, merge and promote into the granted branch) are already covered by the passed
  MG-331 and MG-654 checks (`mcp.r6_promote_merge`, `cli.r6_ws_promote_merge`); they are cited, not rebuilt.

## Assumptions

- "Reopen" is opening the same song storage again in a new session, the step after which a stale or lost anchor would show.
- "Consent record" is the per-user consent store's song grants, the record the studio and CLI read.
