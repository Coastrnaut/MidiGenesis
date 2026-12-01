# Feature Specification: MG-388 Candidate promotion

**Feature Branch**: `worktree-agent-aff07b9121ee7c764` (spec directory `388-mg-388-candidate-promotion`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-388 Candidate promotion: Convert validated candidate to named alternative or staged patch. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Candidate hash retained and main branch untouched until accepted. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (alternatives, branch heads, rejected candidates preserved; no history
rewriting) and section 6 (autonomous work on a draft branch, explicit user promotion; no agent change to accepted main
without explicit approval). Builds on MG-329/MG-363 (validated candidates are saved as agent versions on their own draft
branches, with optional candidate records), MG-380 (named versions), MG-381 (alternatives), MG-382 (origin guard),
MG-384 (selective merge) and MG-387 (history search: the promote decision becomes searchable).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: What counts as a candidate? → A: Any version authored by an assistant (author `agent:<role>`, operation
  agent_patch) on a non-main branch: MG-329 workbench, MG-330 composer, MG-331 assistant and MG-363 role candidates all
  save this way after validation. A person's own version is refused (`ws.promote.candidate`).
- Q: Is the alternative promotion one save? → A: Yes: branch, optional version name, promote decision and a
  `candidate.promoted` record are written in one transaction by the workspace service; any refusal writes nothing.
- Q: How is "candidate hash retained" demonstrated? → A: The promotion record and decision name the candidate version and
  its content hash; the alternative's head is the same version (no copy); for an accepted patch the candidate is the
  second parent of the new version; after promotion and after reopening, the candidate still loads with the same hash.
- Q: What decision does an accepted staged patch record? → A: `promote` (with the candidate version as merge parent and
  the content hash in the rationale), so promotions are distinguishable from ordinary merges in history search.
- Q: Is a staged patch saved? → A: No. Staging writes nothing; the person's session holds it and it can be re-staged from
  the candidate at any time (deterministic).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep a candidate as a named alternative (Priority: P1)

An assistant produced a candidate the musician likes but does not want in the song yet. The musician promotes it to a
named alternative ("Bridge, darker") to keep exploring it, without touching the song as it stands.

**Why this priority**: Promotion is the explicit step from "an assistant proposed" to "the musician keeps this".

**Independent Test**: Promote a stored candidate to an alternative with a name; the alternative's version is exactly the
candidate (same version, same content identity), the version is named, a promote decision is recorded, and every other
branch head (main included) and its history are unchanged.

**Acceptance Scenarios**:

1. **Given** a validated candidate C on its draft branch, **When** the person promotes it to alternative "Bridge darker"
   with version name "Darker bridge", **Then** a new alternative branch whose head is C exists, C carries the name, one
   promote decision names C, and main's head, history and undo state are unchanged.
2. **Given** a promotion record, **When** the workspace is reopened, **Then** the alternative, the name, the decision and
   the candidate's content identity are all still there and verify.

---

### User Story 2 - Stage a candidate as a patch for the song (Priority: P1)

The musician wants the candidate's changes in the song but wants to see what would change first. The candidate is
staged as a patch against the current song: nothing is written until the musician accepts.

**Independent Test**: Stage a candidate against main; main is untouched (same head token); the staged result lists the
changes and any conflicts; accepting commits one version on main whose parents include the candidate version (its
content identity retained in the graph) with a promote decision; a main that moved meanwhile is refused as stale.

**Acceptance Scenarios**:

1. **Given** a candidate prepared on an older main, **When** it is staged, **Then** main's head is unchanged and the staged
   result carries the candidate's identity and the changes.
2. **Given** a clean staged patch, **When** accepted, **Then** main advances by exactly one version, the candidate version
   is its second parent, a promote decision is recorded, and the candidate's content identity is retained.
3. **Given** a staged patch, **When** main changes before acceptance, **Then** acceptance is refused and nothing is
   written.
4. **Given** a candidate that changes locked material, **Then** the conflict is shown and acceptance is refused.

---

### User Story 3 - Only validated candidates, only the person (Priority: P2)

Promotion is refused for anything that is not a verified candidate: a person's own version, a version whose content
does not match the expected identity, damaged content, an unknown version, an assistant trying to promote, or a
read-only workspace.

### Edge Cases

- Candidate content identity differs from what the person saw (expected hash): refused (never promote other content).
- Name collisions (branch or version name): refused before anything is written.
- Promoting the same candidate twice into two alternatives: allowed (two alternatives, same version).
- Staging a candidate already contained in the target: refused as nothing to merge.
- A candidate record (MG-363) given with the candidate: its stored record must name the same version and content;
  otherwise refused.
- Rejected candidates stay stored and can still be promoted later (preserved by default).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to promote a validated candidate (an assistant's saved version) to a new named
  alternative whose head is exactly that version, optionally naming the version, in one save.
- **FR-002**: The person MUST be able to stage a candidate as a patch against a target branch (default the active one),
  seeing the changes and conflicts, with nothing written.
- **FR-003**: Accepting a staged patch MUST be the person's compare-and-commit: refused when the target moved, when
  conflicts remain or when locked material would change; on success one version with the candidate as an additional
  parent and a promote decision.
- **FR-004**: Every promotion MUST verify the candidate's content against the identity the person chose and retain it:
  the promotion record and decision name the candidate version and its content identity, and the candidate version is
  never altered or removed.
- **FR-005**: Main (and every branch other than the new alternative or the accepted target) MUST be untouched until the
  person accepts.
- **FR-006**: Only the person may promote or accept; only versions authored by an assistant are candidates.
- **FR-007**: A given candidate record (MG-363) MUST match the candidate version and content.
- **FR-008**: The studio MUST offer promotion from the Edit menu, keyboard accessible, listing candidates with their
  assistant, provider and summary.

### Non-functional Requirements

- **NFR-001**: Core logic Qt-free and network-free; no schema migration; all writes through the workspace service.
- **NFR-002**: No prompts, transcripts or credentials in promotion records.

### Non-goals

- Deleting or archiving candidates (MG-389); partial promotion beyond the merge scope options of MG-384; automatic
  promotion.

### Error states

- `ws.promote.candidate` not an assistant's version; `ws.promote.hash` content identity differs;
  `ws.promote.record` candidate record mismatch; `ws.service.name` / `ws.version.exists` name taken;
  `ws.service.not_permitted`; `ws.service.read_only`; `ws.service.revision`; `ws.merge.*`, `ws.service.stale`,
  `ws.service.locked` on acceptance; `ws.blob.*`, `ws.envelope.*` damaged content.

### Data ownership

The workspace service writes branches, names, decisions and events; the candidate's version and blobs are immutable and
shared.

### Key Entities

- **Candidate**: an assistant-authored version (and optional candidate record) with its content identity.
- **Promotion**: alternative name, optional version name, rationale; result branch, decision and event.
- **Staged promotion**: candidate identity plus the staged merge into the target.

## Success Criteria *(mandatory)*

- **SC-001**: In every tested promotion, the candidate's content identity after promotion equals the one before, and the
  promoted alternative's head content equals the candidate exactly (100%).
- **SC-002**: Before acceptance, the head token of main and of every other branch is identical to before promotion or
  staging (100% of cases, including refusals).
- **SC-003**: Every refusal case listed in the error states writes nothing (store contents unchanged).
- **SC-004**: An accepted staged patch adds exactly one version whose parents include the candidate.

## Assumptions

- "Validated candidate" means an assistant's saved candidate version (MG-329/MG-363 save only validated results); the
  promotion re-verifies its content.
- A staged patch is held by the person's session (re-creatable from the candidate at any time); it is not stored.
- Accepted staged patches record decision kind `promote` (not `merge`) so history search can find promotions.
