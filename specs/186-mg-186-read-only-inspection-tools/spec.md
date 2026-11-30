# Feature Specification: MG-186 Read-only inspection tools

**Feature Branch**: `worktree-agent-a1868057dddcdd166` (spec directory `186-mg-186-read-only-inspection-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-186 Read-only inspection tools: Expose score summary, sections, notes, harmony, motifs, metric catalog and engine search. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Schema validation, paging and bounded context. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tool names and capabilities? → A: `score.summary`, `score.sections`, `score.notes`, `score.harmony`,
  `score.motifs` (capabilities `score.read` + `workspace.session`), `metrics.catalog` and `engines.search` (capability
  `catalog.read`); all side-effect class `read_only`. Names follow the registry naming rule and contain no forbidden token.
- Q: Does inspecting a project that is listed but not opened open it implicitly? → A: No. Inspection never changes session
  state; an unopened project is refused with `mcp.inspect.not_open` ("open it with workspace.open_project first"). Unknown
  session/project/candidate ids give the workspace codes `mcp.workspace.unknown_session|unknown_project|unknown_candidate`; a
  candidate of another project gives `mcp.inspect.candidate_mismatch`.
- Q: How is "no next page" represented? → A: Every page result has `offset`, `limit`, `total`, `items` and `next_offset`;
  `next_offset` is the integer offset of the next page or `-1` when the page reaches the end (always present, one type).
- Q: How is bounded context measured? → A: As the byte length of the compact JSON result (`structured.dump()`); the bound is
  256 KiB (262 144 bytes). Page maxima are chosen so a full page with maximal fields stays below it; free-text fields (engine
  descriptions, metric formulas/directions, motif provenance) are cut to 512 bytes ending in "..." when longer. A test asserts the
  bound on every fixture response, including a full 500-note page.
- Q: What vocabularies do the engine filters use? → A: `category` is the strategy category string (exact, lowercase, e.g.
  `melody`, `bass`); `role` is a track role name (`drums`, `bass`, `piano`, `lead`, `pad`, `strings`, `arpeggio`, `guitar`,
  `winds`, `brass`, `chords`, `percussion`, `other`) enforced by an enum; `query` is 1..64 bytes, matched case-insensitively
  against id, name, category and description.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Understand an opened project before changing it (Priority: P1)

A user asks Claude to work on a MidiGenesis project through the tool server. After a session has opened the project (MG-185),
Claude reads a compact summary (title, key, tempo, meter, length, tracks with their roles, engines, note counts, locks), then the
section plan, the chord timeline and the motif definitions, and looks at the notes of one track in a bar range. The same views
work on a temporary candidate, so Claude can compare a proposal with the original. Nothing is changed by looking.

**Why this priority**: Every later editing tool (MG-187..MG-195) depends on the model seeing the score of record precisely and
cheaply; without inspection the model would guess.

**Independent Test**: Open a known project in a session, call each score view on the project and on a candidate, and compare the
results with the compiled score; confirm the project revision is unchanged afterwards.

**Acceptance Scenarios**:

1. **Given** an opened project, **When** the summary is requested, **Then** it reports title, key, tempo, meter, PPQ, bar count,
   revision, and per track name, role, channel, program, engine, note count, pitch range and lock/mute flags, matching the score.
2. **Given** an opened project, **When** sections, chords or motifs are requested, **Then** every item of the score appears in
   score order with its timing and lock flag.
3. **Given** a track and a bar range, **When** notes are requested, **Then** exactly the notes of that track starting inside the
   range are returned, in time order, with ids, ticks, bar/beat position, pitch, velocity and lock flag.
4. **Given** a candidate of the project, **When** a view is requested for the candidate, **Then** it describes the candidate,
   not the project.

---

### User Story 2 - Large scores arrive in bounded pages (Priority: P1)

Scores can hold hundreds of thousands of notes. Every list view is paged with an offset and a bounded page size and states the
total and where the next page starts, so the model's context never receives an unbounded result.

**Why this priority**: "Paging and bounded context" is the feature acceptance; unbounded output would exhaust a model context
and make responses slow.

**Independent Test**: Page through all notes of a large track with several page sizes; the concatenation equals the full list
with no duplicates or gaps; every response stays below the size bound.

**Acceptance Scenarios**:

1. **Given** a list larger than the page, **When** pages are read by following the next offset, **Then** the concatenation is the
   complete list in order and the last page has no next offset.
2. **Given** a page size above the maximum or a negative offset, **Then** the call is refused by schema validation before any
   handler runs.
3. **Given** any view on any fixture, **Then** the serialized result is at most 256 KiB.

---

### User Story 3 - Discover metrics and engines (Priority: P2)

Claude searches the registered generator strategies (engines) by text, category and role, and browses the metric catalog by
family, to pick an engine for a track or explain a metric value.

**Why this priority**: Engine and metric discovery are needed by generator tools (MG-187) and critique; they read only built-in
catalogs and need no session.

**Independent Test**: Search for known engine ids, categories and roles and compare with the registry; page through the metric
catalog and compare the count and order with the metric registry.

**Acceptance Scenarios**:

1. **Given** a query text, **When** engines are searched, **Then** results are registered strategies whose id, name, category or
   description contain the text (case-insensitive), in registry order, paged.
2. **Given** a category or role filter, **Then** only strategies of that category or role are returned.
3. **Given** the metric catalog request, **Then** every registered metric is reachable by paging, with id, family, category,
   kind, units, direction, scope and advisory range.

### Edge Cases

- Project not opened in the session (`mcp.inspect.not_open`), unknown project, unknown candidate, candidate of another project
  (`mcp.inspect.candidate_mismatch`), closed session: typed error, nothing changed.
- Unknown track name or a bar range outside the score: typed error (unknown track) or an empty page (range without notes).
- Offset beyond the total: empty page, total reported, no next offset.
- A query with no match: empty page with total 0.
- Arguments with unknown properties, wrong types or out-of-range numbers: refused by schema validation with JSON-pointer issues.
- Long free-text fields (descriptions, formulas): truncated to a fixed bound with an explicit marker.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST expose seven read-only tools: score summary, sections, notes, harmony (chords), motifs, metric
  catalog and engine search, registered in the existing tool registry with closed, bounded input schemas and declared output
  schemas.
- **FR-002**: Score tools MUST address material only by the opaque session, project and optional candidate identifiers of MG-185;
  the project MUST already be opened in that session; a candidate MUST belong to that project and session.
- **FR-003**: Every inspection tool MUST be classified read-only and MUST NOT change any session, project, candidate or file;
  the project and candidate revisions MUST be unchanged after any inspection.
- **FR-004**: Every list view MUST be paged: an offset (>= 0) and a page size (1..max, default) validated by schema; results
  MUST report the total count, the offset and limit used and the next offset (`-1` at the end).
- **FR-005**: Page maxima: notes 500, sections/chords/motifs/metrics/engines 200; every serialized result MUST stay at or below
  256 KiB, with long free-text fields truncated to 512 bytes.
- **FR-006**: The notes view MUST filter by track name and an optional 1-based inclusive bar range, return notes in score order
  (start, pitch) and report each note's id, start, duration, end, 1-based bar, beat offset in the bar (ticks), pitch, velocity
  and lock flag.
- **FR-007**: Engine search MUST filter registered strategies by case-insensitive text, category and role, in registry order;
  metric catalog MUST filter by family and kind, in registry order.
- **FR-008**: Errors MUST be typed (`mcp.inspect.*` or the workspace codes) and MUST NOT include file-system paths.
- **FR-009**: The tools MUST be available in the Qt-free tool service and the stdio server; the interop goldens are regenerated
  only by the documented review procedure.

### Key Entities

- **Inspection target**: session id, project id, optional candidate id, resolved to an in-memory project (plan + score).
- **Page**: offset, limit, total, next offset, items.
- **Engine record**: id, name, version, category, roles, parameter names.
- **Metric record**: id, family, category, kind, units, direction, scope, advisory low/high.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a reference project, summary, sections, chords and motifs agree with the compiled score on 100% of fields
  checked; the notes concatenated over all pages equal the track's notes exactly (count, ids, order).
- **SC-002**: 100% of at least 12 invalid argument cases (unknown property, wrong type, page size too large, negative offset,
  bad id pattern, oversized query) are refused by schema validation.
- **SC-003**: Every inspection result on the fixtures is at most 256 KiB, including a project with at least 5 000 notes.
- **SC-004**: Project and candidate revisions and the number of session candidates are unchanged after every inspection call;
  all existing tests stay green in Debug, Release and core-only builds.

## Non-goals

- No score editing, generation or candidate creation (MG-187..MG-195), no metric computation on scores (later critique
  features), no MIDI export, no file reading beyond MG-185's project open.

## Assumptions

- MG-182..MG-185 exist (protocol, registry, stdio server, workspace sessions); the generator registry and metric registry are
  the authoritative catalogs.
- Bars in tool arguments and results are 1-based (MGL convention); ticks are the score's integer ticks.
