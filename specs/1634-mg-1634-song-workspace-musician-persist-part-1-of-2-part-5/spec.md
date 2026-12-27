# Feature Specification: Promote refuses a stale revision (CAP-0254 AC-1)

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1634 (CAP-0228 AC-5): merged into CAP-0254 AC1 per the lead, no separate acceptance. Test
backlog.cap_0254.ac01 [fail: promote proceeds on a stale revision].

**On main today (mostly met)**: promoting an assistant's candidate into main needs the main version the person
reviewed. The song tool's `promote` with a base that is no longer main's newest version is refused
(ws.service.stale, exit 7) and the song is unchanged (MG-654; test cli.r6_ws_promote_merge,
tests/workspace_qt/test_r6_ws_promote_merge.cpp:480-486). The tool for assistants (song.promote over the
model-tool protocol) shares the same promotion path, and its merge twin's stale case is checked
(tests/core_standalone/r6_mcp_promote_merge_check.cpp:243), but no check covers song.promote with a stale base, and
no test carries the AC's name.

**Smallest testable reading** (the ledger names the test only as "backlog.cap_0254.ac01" and no other id owns CAP-0254
AC-1): this feature registers `backlog.cap_0254.ac01_promote_refuses_stale_revision`, covering both routes (song tool
and assistant tool), each refusing a promote whose base is stale with nothing written.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Which name does the AC test get? → A: backlog.cap_0254.ac01_promote_refuses_stale_revision (the ledger gives only
  the prefix); the lead may rename it when CAP-0254 AC-1 gets its own id, a one-line registration change
- Q: Is the AC one test or two? → A: One name over the two routes: the assistant route's check program runs under the AC
  name, and the song tool's existing stale case stays in cli.r6_ws_promote_merge, cited as evidence
- Q: How does the assistant's tool see main move? → A: The test host's person commits on main between the preview and
  the apply, the same way the merge stale case does

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A promote never lands on a version the person did not review (Priority: P1)

A musician previews an assistant's candidate against main and then edits main by hand. Applying the old preview is
refused with "stale" and main stays as the person left it, whether the promote came from the song tool or from an
assistant's tool call.

**Independent Test**: preview, a person's edit on main, apply with the old base: refused (stale) on both routes; main's
newest version and the number of versions are unchanged; applying with the new base then works.

**Acceptance Scenarios**:
1. **Given** a preview taken before main moved, **When** the song tool applies it, **Then** it is refused as stale and
   nothing is written.
2. **Given** the same through the assistant's tool, **When** it applies, **Then** it is refused as stale and nothing
   is written.
3. **Given** the refusal, **When** the person previews again and applies with the new base, **Then** the promote works.

### Edge Cases

- A base that is a well-formed version of another branch: refused as stale (already checked for the song tool).
- A missing base on apply: refused as "base required" (already checked for merge; applies to promote the same way).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A promote MUST be refused when its base is not the newest version of the branch it promotes into (main),
  on the song tool and on the assistant's tool, with the stale reason.
- **FR-002**: The refusal MUST write nothing: main's newest version and the version count stay the same.
- **FR-003**: A promote with the current base MUST still work after a refusal.
- **FR-004**: The assistant's route MUST run under the AC's test name; the song tool's route stays checked by its
  existing test (cited as evidence), so both routes are covered.

### Key Entities

- None new.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 routes refuse a stale promote; 0 versions are added by the refusals.
- **SC-002**: The promote with the current base succeeds on 2 of 2 routes.

## Assumptions

- Song kinds: workspace songs (promotion is a workspace operation between branches); a classic `.mgproj` song has no
  branches or candidates.
- Offline; no provider calls or spend; the assistant's tool call comes from a test host, not a model; no metric rows.
- No product change is expected; if the assistant route is not refused on main, the fix is part of this feature and is
  one stale check before the commit.
- MG-1634 carries no acceptance of its own (CAP-0228 AC-5 was merged into CAP-0254 AC-1 by the lead).
