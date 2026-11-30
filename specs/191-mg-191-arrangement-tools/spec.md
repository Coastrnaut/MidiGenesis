# Feature Specification: MG-191 Arrangement tools

**Feature Branch**: `worktree-agent-aff244ded4e2b1d4b` (spec directory `191-mg-191-arrangement-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-191 Arrangement tools: Expose orchestration, role assignment, sections, transitions and density. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven-role test and change scope. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, classes and capabilities? → A: Read-only over an opened project or candidate (`score.read`):
  `arrangement.roles`, `arrangement.density`, `arrangement.orchestrate` (preview). Read-only over the catalog (`catalog.read`):
  `arrangement.templates`, `arrangement.sections`, `arrangement.transition`. Candidate write (`candidate.write`, `score.read`):
  `arrangement.apply` (MGL `adjust_track` per named part).
- Q: What is the expected register of a role and what is out of register? → A: The library's default orchestration lanes
  (e.g. bass 28..55, lead 67..91, pad 48..72); drums and percussion have no lane (`lane: null`, fit not applicable). A note is out of
  register when its pitch lies outside its role's lane. A heuristic `suggested_role` is NOT offered (role changes are plan edits,
  MG-194); the seven-role test checks reported roles against the plan.
- Q: How is density measured? → A: For each score section (label, start bar, bars) and each part: onsets starting in the section,
  and notes per beat = onsets / beats of the section (beats of the meter in effect); `active_roles` = roles of parts with at least
  one onset in the section, unique, in role order; empty projects return zero counts.
- Q: How is the orchestration preview bounded and lock-safe? → A: It runs the library pass on a copy of the score's unlocked parts
  only (locked parts are excluded and reported as `skipped_locked`; locked notes are never changed by the pass); per part it reports
  `pitches_moved` and `notes_thinned` (count before − after) and the clash count over all parts before and after. Nothing is stored.
- Q: How is change scope enforced for `arrangement.apply`? → A: `changes` 1..16 entries {`track`, `mute`?, `program` 0..127?,
  `channel` 1..16?, `transpose` −48..48?, `velocity_offset` −126..126?}, distinct tracks, at least one setting each
  (`mcp.arrangement.empty_change`, `mcp.arrangement.duplicate_track`). After the transaction every base part not named must be
  identical in the candidate (properties, notes, controls), and sections, chords and meters identical; otherwise the candidate is
  discarded (`mcp.arrangement.scope`). The result lists `scope` {`declared`, `changed`, `unchanged`}; `changed` ⊆ `declared`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Understand how a project is arranged (Priority: P1)

Claude opens a project with several parts (for example seven parts in seven roles: drums, bass, piano, lead, pad, strings,
arpeggio) and asks which role each part plays, whether each part sits in the register expected for its role, how dense each part
is in each section, and what an orchestration pass would change (octave moves into the expected register, thinning beyond a
density budget, clashes between parts) — without changing anything.

**Why this priority**: arrangement decisions start from an accurate picture of the parts; the seven-role test is the acceptance.

**Independent Test**: Open a seven-role fixture; check that all seven roles are reported, each part's register and note counts
equal values recomputed from the score, per-section density equals an independent count, and the orchestration preview reports
the same changes as running the library pass on a copy while the project stays unchanged and locked parts are untouched.

**Acceptance Scenarios**:

1. **Given** a seven-role project, **When** roles are inspected, **Then** seven distinct roles are reported with per-part register,
   note count, expected register and out-of-register count.
2. **Given** the same project, **When** density is inspected, **Then** each section lists each part's note count and notes per beat,
   and which roles are active.
3. **Given** the same project, **When** an orchestration preview runs, **Then** the reported moves, thinning and clash counts match
   an independent run, locked parts are never changed, and the project revision is unchanged.

---

### User Story 2 - Plan sections and transitions (Priority: P1)

Claude lists arrangement templates, expands one (or a custom section list) into a section plan with bar ranges, energy and the
roles that play in each section, and asks for a transition (fill, pickup, riser, bridge) leading into a section boundary.

**Independent Test**: Expand templates and a custom list; check bar ranges are contiguous and sum to the total; generate each
transition kind and check every event lies in the window before the boundary.

**Acceptance Scenarios**:

1. **Given** a template id or alias, **Then** the sections, bar ranges, energy and roles of the catalog entry are returned with total
   bars and duration at the tempo.
2. **Given** a malformed custom section list or unknown template, **Then** a typed refusal is returned.
3. **Given** a boundary bar and a window, **Then** every transition event lies inside the window that ends at the boundary.

---

### User Story 3 - Change part settings as a scoped candidate (Priority: P2)

Claude mutes, transposes, re-voices (program, channel) or rebalances (velocity offset) named parts as one temporary candidate made
by the transactional change mechanism. Only the named parts may change; the candidate reports exactly which parts changed and is
discarded if anything outside the declared scope changed. Locks and the base revision are respected; nothing is written to disk.

**Independent Test**: On the seven-role fixture change two parts; check that exactly those two differ from the project and the
other five are identical; repeat with a locked part and a stale revision (refused, no candidate).

**Acceptance Scenarios**:

1. **Given** changes for parts P and L, **Then** a candidate exists in which only P and L differ from the base and the result
   lists them as the changed scope.
2. **Given** a locked part, an unknown part, a duplicate part, a stale revision or an out-of-range transposition, **Then** the
   request is refused with a typed reason and no candidate is stored.

### Edge Cases

- A part with no notes: register and density reported as empty (counts 0), never invented.
- A part whose role has no expected register (drums, percussion): register fit not applicable.
- Orchestration of a project with locked parts or locked notes: those are excluded from changes and reported.
- A transition window before bar 1: refused.
- A change entry that changes nothing: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST report each part's role, register, note count, expected register for its role and out-of-register
  count, and the set of distinct roles present.
- **FR-002**: The server MUST report per-section, per-part density (notes, notes per beat) and active roles per section.
- **FR-003**: The server MUST preview an orchestration pass (octave moves into role registers, density thinning, clash resolution)
  on a copy, reporting changes per part and clashes before and after; locked parts and notes are never changed.
- **FR-004**: The server MUST list arrangement templates and expand a template or a custom section list into sections with bar
  ranges, energy, roles, total bars and duration.
- **FR-005**: The server MUST generate a transition (fill, pickup, riser, bridge) in a window ending at a boundary.
- **FR-006**: The server MUST change part settings (mute, program, channel, transposition, velocity offset) of named parts as a
  workspace candidate only through the transactional change mechanism, report the changed scope and discard any candidate in which
  something outside the declared parts changed.
- **FR-007**: Results are deterministic; all randomness (if any) comes from an explicit seed.
- **FR-008**: Arrangement tools are read-only except the change tool (candidate write); no shell, file, network or process
  capability; results are bounded.

### Key Entities

- **Part summary**: name, role, engine, notes, low/high pitch, expected register, out-of-register count, muted, locked.
- **Section density**: section label, bar range, per-part notes and notes per beat, active roles.
- **Section plan**: label, type, start/end bar, bars, energy, roles; totals.
- **Scoped change**: part name and settings; changed scope and unchanged parts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the seven-role fixture 100% of seven roles are reported and every per-part and per-section figure matches an
  independent recomputation.
- **SC-002**: Orchestration previews leave the project revision unchanged in 100% of runs and never change locked material.
- **SC-003**: Scoped changes alter exactly the declared parts in 100% of runs; locked, stale and invalid requests are refused
  100% of the time.
- **SC-004**: 100% of transition events lie inside their window; existing tests stay green in Debug, Release and core-only builds.

## Non-goals

- No change of a part's declared role or adding/removing parts (plan edits belong to MG-194), no regeneration (MG-187/MG-190),
  no writing candidates to disk, no audio.

## Assumptions

- MG-183..MG-190 exist; orchestration lanes, clash detection, arrangement templates, form parsing and transitions are reused
  unchanged; part settings use the MGL `adjust_track` transaction.
