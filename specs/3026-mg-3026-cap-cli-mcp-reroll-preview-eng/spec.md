# Feature Specification: MG-3026 Reroll preview over CLI and MCP

**Feature Branch**: `feat/spec-ahead-6` (spec folder `3026-mg-3026-cap-cli-mcp-reroll-preview-eng`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..tasks and analyze only)

**Input**: Ledger acceptance: "preview lists active parameters and note families reroll changes; oracle: pass when this holds; planted run where it does not (test must reject)" (source CX016-0251, capability cli-mcp reroll-preview).

**Dependency**: the MCP tool `generator.apply` (regenerate a track region with a strategy and a seed as a candidate) and the library's region regeneration with its per-track report (MG-1059, MG-3472, MG-1061, MG-3852). No unpassed predecessor.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead brief): documented reversible defaults, not owner approvals.

- Q: What is the tool's name? → A: `generator.preview` (beside `generator.apply` in the same registry group), with the side effect "none".
- Q: Does the preview need the candidate or session arguments that apply needs? → A: It takes the same arguments, including session_id, project_id, base_revision and an optional candidate_id; the base revision is checked the same way, so a stale preview is refused as apply would refuse it.
- Q: How is a parameter's origin decided? → A: given = present in the call; recorded = read from the song (the track's recorded engine, the song's stored pad and bass guard); default = the role default or the documented default; the strategy and the seed are required by the tool, so they are always given.
- Q: How do counts compare with apply when apply runs the pad and bass guard repairs? → A: Totals are compared after the guard, as apply reports them; the guard's repairs are listed in the preview too.
- Q: Does the in-app model's role tool subset get the new tool now? → A: No change to any role subset in this feature; it stays available to MCP clients; adding it to a role is a later choice under the 20-tool cap.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a reroll would do before making a candidate (Priority: P1)

An AI agent (Claude Code over MCP, or the in-app model) or a person at the command line wants to reroll the bass in the chorus with a new seed. Before any candidate is made, they ask for a reroll preview with the same arguments. The preview lists every parameter that will actually take effect (the strategy and where it came from, the seed, the region, context reading, the pad and bass guard, and any other option that is switched on) and the note families that would change: for each track role touched (for example bass, melody, chords, drums), how many notes would be removed, added and modified, and which roles stay unchanged. Nothing is written.

**Why this priority**: AC-1. Today the only way to see the effect is to make a candidate.

**Independent Test**: Over the MCP stdio server with a fixture project, call the preview with the arguments of a known `generator.apply` call; the listed counts per role equal those of the candidate that `generator.apply` then makes with the same arguments; the project, its candidates and its revision are unchanged after the preview. A planted preview that omits an active parameter (for example the context section) or reports counts that differ from the apply run is rejected.

**Acceptance Scenarios**:

1. **Given** a valid set of reroll arguments, **When** the preview is called, **Then** it returns the active parameters (each with its value and origin: given, recorded or default) and one entry per note family with removed, added and modified counts.
2. **Given** the same arguments, **When** `generator.apply` runs afterwards, **Then** its notes_added, notes_removed and notes_modified equal the preview's totals.
3. **Given** arguments that apply would refuse (a locked region, a wrong base revision, an unknown strategy), **Then** the preview returns the same error code and writes nothing.
4. **Given** any preview, **Then** no candidate, file, revision or session state is created or changed.

---

### User Story 2 - The command line reaches the same preview (Priority: P2)

A person scripting at the command line uses the MCP stdio server the command line starts and calls the same preview tool; the reply is the same JSON. No separate command-line flag is added.

**Independent Test**: tools/list over the MCP stdio server lists `generator.preview` with its catalog line (the existing stdio catalog check); the tool call itself is the same registry call that US1 tests.

### Edge Cases

- Options switched off or left at their default are listed only when they change the result (for example "context: off" is not listed; "guard_pad_bass: on (stored)" is listed).
- A track whose region is fully locked: refused as apply refuses it (regen.locked).
- Drums: the family is "drums" for the drum and percussion roles.
- The seed is always listed, as given.
- The preview is deterministic: the same arguments on the same revision give the same bytes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The MCP tool registry MUST offer the read-only tool `generator.preview` that takes the same arguments as `generator.apply` (including session_id, project_id, base_revision and an optional candidate_id) and writes nothing (no candidate, no file, no revision).
- **FR-002**: The preview MUST list each active parameter with its value and origin (given | recorded | default; the strategy and the seed are always given); a parameter is active when it is given, or when its stored or default value changes the result. The list MUST include every setting the chosen engine declares, with the value the engine really receives on this route and its origin: recorded (the track's PARAM, or the section's ENERGY where the compiler hands it to the engine) or default. A recorded PARAM that is not used on this route is listed as "recorded, not used with context". A section that names its own ENGINE is listed with it. A setting whose value differs between the sections of the region has one entry per section. (Corrected 2027-01-01 from the research note QUX, checked against the code.)
- **FR-003**: The preview MUST list one entry per note family (track role) in the region with removed, added and modified counts, and list families that stay unchanged. Left-out counts are given only where the route counts them: with context: locks (per family), collision, register, protected, clipped at the end; without context: same-pitch overlap. A count the route does not make is absent, never 0.
- **FR-004**: The preview's removed, added and modified totals MUST equal those that apply reports for the same arguments and revision, after the pad and bass guard (whose repairs the preview also lists).
- **FR-005**: Refusals MUST use apply's codes, including the check for changed locked material. One exception: a full candidate store does not stop a preview; the reply then says that apply would be refused for lack of room (`apply_refused_now`).
- **FR-006**: The reply MUST be deterministic for the same arguments and revision.
- **FR-007**: The new tool MUST be read-only in the tool registry (capability score.read only, no candidate write) ; no role tool subset changes in this feature (the 20-tool cap per role is untouched).
- **FR-008**: `generator.apply`'s arguments, reply and stored candidates stay byte-identical. The tool catalog fixture gains exactly one line for the new tool, stated explicitly in the change; apply's catalog line is unchanged.
- **FR-009**: Tests use fixture projects only; no provider calls.

### Key Entities

- **ActiveParameter**: name, value, origin (given | recorded | default).
- **NoteFamily**: role name, tracks, removed, added, left out, changed (yes | no).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the fixture calls, the sum over families equals apply's removed, added and modified counts, on both routes, in 100% of cases.
- **SC-002**: 0 bytes change in the project folder and candidate store after a preview.
- **SC-003**: Every active parameter of the fixture calls is listed (100%).
- **SC-004** (not run as planted faults: decision 494, no risk area; the same facts are ordinary checks): Each planted preview (missing parameter; wrong counts) is rejected.

## Assumptions

- "Reroll" is the existing regenerate-region tool `generator.apply` (palette synonym "reroll" for actionRegenerate).
- "Note families" are track roles, grouped as the role list of the convenience generators (drums and percussion together).
- The command line reaches the tool through the MCP stdio server; no new command-line command is added.
- No metric registry rows.

## Notes

- Estimate about 3 h. No split proposed.
