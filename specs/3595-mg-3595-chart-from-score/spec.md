# Feature Specification: MG Chart from score, minimum (trace, refresh and exact event delta)

**Feature Branch**: `feat/mg-3595-f8-min`

**Created**: 2026-12-14

**Status**: Draft

**Ledger**: MG-3595 is reserved for design v2 F8 (owner decision 99, via the PM). It is not yet in
`.autonomy/ledger.json`, and `mg_ledger` has no bind command. The lead allocates or binds it.

**Input**: User description: "MG-3595 = design v2 F8 minimum (score -> chart). Stable event trace for every note of a
chart expansion (source event, placement, repeat ordinal, part, and for derived notes the parent and a child ordinal);
a source-preserving refresh of a chart version that returns the saved text unchanged plus a versioned exact event
delta (insert, delete, replace for notes and controls) bound to the source SHA and the stable note ids, proved to
reproduce the current score; unrepresentable edits refused with the first mismatch named; canonical export in this
stage is the deterministic mg.chart.refresh/1 object; surfaces core, `studio chart from-score` and MCP
chart.from_score; read only. Reuse F1 and F5; never redefine them."

## Context

In plain words: after a person edits a song that the AI wrote in MG Chart, this feature tells the AI exactly which
notes and controller moves changed since its chart, without rewriting the chart and without guessing. Anything it
cannot describe that way is refused with the first difference named.

Sources:
- The PM's design v2 entry and the owner's decisions on it (STEER.md on `steer/codex`, 2026-12-14 16:50-17:21 EST).
- Codex's review 2e904db23, section "F8, two separate promises".
- The lead's note that F8 adds derived-event identities before F3.

After a person edits a chart song (piano roll, MGL or a staged proposal), the score no longer equals the expansion of
the saved chart text. MG-3589 then refuses the send as stale, and the AI loses its compact view of the song. Design v2
approves F8 in stages. The minimum stage does three things:
- It keeps the original expansion.
- It describes each edit as an exact event delta against that expansion, bound to the source digest and to stable event
  identities.
- It refuses, with the first mismatch named, whatever the delta cannot carry.

Codex: "Legacy N lines cannot encode every edit". So this stage writes no chart text.

Today derived and layered notes carry no identity at all (`chart:derived`). Loop passes reuse one identity for every
repeat. So no edit can be traced back to "the second repeat of this placement" or "this child of that source note".

## Clarifications

### Session 2026-12-14

- Q: Does this stage rewrite the chart text after an edit? → A: No. The saved text is returned byte for byte, and the
  edit travels as the delta. A standalone score-to-chart writer is a later F8 stage (design v2: "Approve F8 in
  stages"). Reversible default: the smallest safe surface.
- Q: What is the base the delta is measured against? → A: The score that importing the kept source gives today: the
  same text, dialect, timing rules, writer and build date as the MG-3573 import. The kept source hash must match the
  text, and the kept timing version must be the current one. Otherwise the refresh is refused.
- Q: How are notes matched between the base and the current score? → A: By their stable note ids, which the import
  gives and every edit keeps. A note id in the base but not in the current score is deleted. An id only in the current
  score is inserted. Same id with a changed start, length, pitch, velocity or articulation is a replacement. Controls
  have no ids: they are compared per lane in order. Equal leading and trailing runs are kept, and the rest is replaced
  pairwise, then inserted or deleted.
- Q: What do "ids, locks and authorship reported separately" mean here? → A: Note and track lock flags, mute, solo,
  track group, engine labels and metadata outside the chart keys do not decide equality. They are listed in the
  result (locked lanes, locked notes, changed lock flags) and never refused.
- Q: Which differences cannot be carried? → A: Anything that is not a note or a control of an existing lane:
  - the title, key or key changes, chords, sections, motifs, seed, or the tempo and metre maps;
  - the lane list (count, order, id, name, role, channel, program or source route);
  - a missing or mismatched chart source, or another timing version;
  - a source that F1 chart_check blocks, or a source that no longer builds.
  Each is refused with the first mismatch named.
- Q: What is the trace of a note? → A: Every note of the base carries:
  - its source event (`<pattern>#<n>`);
  - its placement (`s<section>.l<statement>.p<position>`);
  - its repeat ordinal (the pattern pass inside the placement, from 0);
  - its part (the index of the note among the notes that one event pass makes, from 0).
  A derived or layered note carries instead its parent note's trace, the derivation (section derive line or LAYER, by
  section and job), and its child ordinal among that parent's children. The trace is kept beside the score. It never
  changes the score, its note motif labels, the SMF bytes or the content hash of any version.
- Q: Which surfaces are there, and how do they take the song? → A:
  - the core function, on a score;
  - `studio chart from-score` on a studio project (the branch head, or `--revision`);
  - the MCP read tool `chart.from_score` on the bound song workspace id (as F5's `project_id`), main head.
  All three return the same `mg.chart.refresh/1` object.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unedited chart song refreshes to its own text (Priority: P1)

The AI asks for the chart of a song imported from MG Chart that nobody has edited. It gets the saved text back byte
for byte, an empty delta and the verdict `unchanged`.

**Why this priority**: no-edit byte identity is the first promise of F8. Without it nothing else can be trusted.

**Independent Test**: import each committed fixture chart. Refresh the head. Check the verdict is `unchanged`, the text
equals the source bytes and their SHA-256, and the delta is empty.

**Acceptance Scenarios**:

1. **Given** an unedited chart version, **When** it is refreshed, **Then** the verdict is `unchanged`, the returned text
   is the kept source byte for byte, and the delta lists nothing.
2. **Given** the same version refreshed twice, **When** the two results are compared, **Then** they are byte-identical
   (canonical export is deterministic).

---

### User Story 2 - An edited song refreshes to its text plus an exact event delta (Priority: P1)

A person deleted the note of the second repeat of one placement, moved a derived bass note, raised one velocity and
added a note early in the song. The refresh returns the saved text unchanged and a delta of four entries. Each entry
names its kind and the lane, and carries the old and new event. Each touched base note also carries its trace and its
source event's fan-out. Applying the delta to the re-expanded source gives the current score exactly.

**Why this priority**: this is how the AI keeps reading the present song after a human edit, without the chart text
being flattened or rewritten.

**Independent Test**: import a fixture, commit one edit of each kind, refresh. Check the delta entries, their traces,
and that applying the delta to the base reproduces the current score under v2 equality.

**Acceptance Scenarios**:

1. **Given** a deleted note from the second repeat only, **When** refreshed, **Then** one `delete` entry carries that
   note's trace with repeat ordinal 1, and the other repeats are untouched.
2. **Given** an edited derived note, **When** refreshed, **Then** its entry carries the parent's trace, the derivation
   and the child ordinal. Two children of one source note have different traces.
3. **Given** an inserted note early in the song, **When** refreshed, **Then** one `insert` entry is listed. No later
   note is listed: nothing is re-expanded with new randomness or swing.
4. **Given** tied controls (two controller events on one tick), a changed bend value, or a note shorter than 5 ticks,
   **When** refreshed, **Then** the delta reproduces the score exactly, in control order.
5. **Given** any delta, **When** it is applied to the base, **Then** the result equals the current score under v2
   equality. The result says so (`verdict: delta`, `reproduces: true`).

---

### User Story 3 - What the delta cannot carry is refused, never flattened (Priority: P1)

A person changed the tempo, renamed a lane or added a section. The refresh refuses. It names the first mismatch
("tempo map: tick 0 500000 us became 461538 us") with a stable code, returns no delta and writes nothing.

**Why this priority**: the owner's rule is that nothing is silently flattened. A stale send stays refused.

**Independent Test**: one edited copy per unrepresentable kind. Each is refused with its code and a first-mismatch
sentence.

**Acceptance Scenarios**:

1. **Given** a changed tempo map, metre, sections, title, key, chords or lane list, **When** refreshed, **Then** the
   verdict is `refused`, the code is `chart.refresh.unrepresentable`, and `mismatch` names the first difference.
2. **Given** a version whose kept source hash or timing version does not match, **When** refreshed, **Then** it is
   refused with `chart.refresh.source_mismatch` or `chart.refresh.timing_version`.
3. **Given** a score that is not a chart version, **When** refreshed, **Then** it is refused with MG-3573's
   `chart.project.no_source`.
4. **Given** a kept source that F1 blocks, **When** refreshed, **Then** it is refused with F1's error codes, and
   `diagnostics` holds F1's findings unchanged.

---

### User Story 4 - Every surface gives the same answer (Priority: P2)

The studio command and the MCP tool give the core's object byte for byte, so an outside agent and the studio see one
answer.

**Why this priority**: the studio and outside agents must not disagree about the present song.

**Independent Test**: one unchanged, one delta and one refused version through the core, `studio chart from-score` and
MCP `chart.from_score`. Compare the JSON.

**Acceptance Scenarios**:

1. **Given** the same version, **When** refreshed through the core, the CLI and MCP, **Then** the three objects are
   byte-identical.
2. **Given** a racing revision (the branch moved after the caller read it), **When** refreshed with the older revision
   through the CLI, **Then** the answer is about that revision and names it. With the head, it names the head.

### Edge Cases

- A delta that applies but does not reproduce the current score (an internal fault): refused with
  `chart.refresh.not_reproduced`. It is never returned as a valid delta.
- A note whose trace is not unique within the base (should not happen): the refresh still returns a valid delta. The
  ambiguous traces are counted in `trace_collisions` and never hidden.
- Same-pitch trimming dropped a note at import (under 5 ticks): it is not in the base, so it is neither traced nor
  listed.
- A locked lane whose notes changed: the delta lists the change as usual, and `locks` names the lane. Lock rules are
  enforced by the commit path (MG-3573), not here.
- Empty lanes: kept in the lane list and compared like any other lane.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The expansion MUST give every base note a trace:
  - source event, placement, repeat ordinal and part;
  - for derived or layered notes: the parent trace, the derivation (section index and job index, or LAYER) and the
    child ordinal.

  The trace text key MUST be stable for the same source, dialect and timing version. A derived note's source event
  and placement are those of the root written event its parent chain starts from.
- **FR-002**: Traces MUST NOT change the expanded score, the note motif labels, the SMF bytes or any version's content
  hash. Every existing chart fixture and golden MUST stay byte-identical.
- **FR-003**: The refresh MUST rebuild the base from the kept source exactly as the MG-3573 import does (text, dialect,
  writer and build date), after checking the kept source SHA-256 and the timing version.
- **FR-004**: Equality MUST be design v2's whole-score equality, on both scores in their stored (workspace
  serialization) form:
  - lane order including empty lanes, and each lane's id, name, role, channel, program and source route;
  - every note's start, length, pitch, velocity and articulation, after swing and seeded timing;
  - each lane's controls in order (type, tick, number and value, including ties);
  - the tempo map in microseconds, the metre map, sections, title, key, key changes, chords, motifs and seed.

  Note ids, lock flags, mute, solo, group, engine and metadata outside the chart keys MUST NOT decide equality. They
  are reported separately.
- **FR-005**: When the current score equals the base, the result MUST be verdict `unchanged`, the kept source text
  byte for byte, and an empty delta.
- **FR-006**: When only notes and controls of existing lanes differ, the result MUST be verdict `delta`, the kept source
  text byte for byte, and a versioned delta (`mg.chart.delta/1`) bound to the source SHA-256 and the timing version:
  - Each note entry MUST carry its kind (`insert`, `delete`, `replace`), the lane (index and name), the note id, and
    the old and/or new event (start, length, pitch, velocity, articulation).
  - Delete and replace entries MUST also carry the base note's trace and the number of base notes made from the same
    source event (`fan_out`). For a derived or layered note, the source event is the root written event its parent
    chain starts from, so `fan_out` counts the derived copies too.
  - Control entries MUST carry their kind, the lane, the position in the base list and the old and/or new event.
- **FR-007**: The result MUST state that applying the delta to the base reproduces the current score under FR-004
  (`reproduces: true`). If it does not, the refresh MUST refuse with `chart.refresh.not_reproduced`.
- **FR-008**: Any other difference MUST be refused with `chart.refresh.unrepresentable` and a `mismatch` sentence
  naming the first difference in FR-004's order. Other refusals:
  - `chart.refresh.source_mismatch`: the kept SHA-256 is not the text's;
  - `chart.refresh.timing_version`: another timing rules version;
  - MG-3573's `chart.project.no_source`: no kept source or dialect;
  - F1's error codes: chart_check blocks the source;
  - the build's own code: the source does not build;
  - `chart.refresh.untraced`: a note of the rebuilt chart has no trace (FR-001 broken; an internal fault).

  A refusal MUST return no delta.
- **FR-009**: The refresh MUST be read only: it MUST NOT write a file, a version or the score, and MUST NOT call a
  provider or the network. It MUST be deterministic: the same score gives the same object byte for byte.
- **FR-010**: The result MUST report locks and authorship separately (a section's lock flag is compared the same way:
  reported, never a mismatch; a motif-label-only note edit is listed in `other_changes`, never in the delta):
  - locked lanes, locked notes and lock flags changed since the base;
  - the writer of the chart (the MG-3573 writer label).
- **FR-011**: The core function, `studio chart from-score` (project head, `--branch` or `--revision`) and the MCP read
  tool `chart.from_score` (input `project_id`, the bound song workspace id, main head) MUST return the same
  `mg.chart.refresh/1` object. The MCP tool takes no path and has no write effect. The CLI exits 0 for `unchanged`,
  `delta` and `refused`; 2 for usage errors (`--branch` with `--revision`, a malformed revision id); workspace
  errors (no project, an unknown revision, a busy or damaged store) take the shared studio exit mapping (3, 4, 5 or 7). Byte identity across the surfaces holds for every result
  that fits the MCP result cap; a larger result is the MCP layer's own refusal, never a cut object.
- **FR-012**: F1's diagnostic type, codes, severity, phase and blocking answer, and MG-3573's metadata keys and
  `chart.project.no_source`, MUST be reused, never redefined.

### Key Entities

- **Note trace**: where a base note came from (FR-001), with a stable text key.
- **Event delta** (`mg.chart.delta/1`): the note and control entries that turn the base into the current score.
- **Refresh result** (`mg.chart.refresh/1`):
  - the verdict (`unchanged`, `delta` or `refused`), the source text and SHA-256, the dialect, the timing version and
    the revision;
  - the delta (present only on `delta`), `reproduces`, refusals with `mismatch` (present only on a refusal), F1
    diagnostics;
  - the locks and authorship report, and the trace collision count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every corpus chart that imports (MG-3574, both dialects), an unedited refresh returns the saved
  bytes, verdict `unchanged` and an empty delta (0 failures). Charts that do not import are counted per dialect beside
  the total, never dropped.
- **SC-002**: On every corpus chart that imports, a set of planted edits (one deleted, one moved and one inserted note,
  one changed control) gives a delta that reproduces the edited score exactly (0 mismatches), with traces on every
  delete and replace entry.
- **SC-003**: Every note of every corpus base has a trace, and trace keys are unique within each song. Collisions are
  reported as a count and must be 0.
- **SC-004**: The acceptance variants each give the expected verdict and entries:
  - second repeat only, derived child (two children told apart), over/mute/ring, early insert, tied controls, short
    note, locked lane, racing revision;
  - one refusal per unrepresentable kind.
- **SC-005**: Core, CLI and MCP objects are byte-identical on an unchanged, a delta and a refused version.
- **SC-006**: Every existing chart test and golden stays byte-identical (traces change no output).
- **SC-007**: One refresh of any corpus song finishes in under 1 second on the record machine. The slowest song and
  its time are reported.

## Assumptions

- F1 (MG-3593) and F5 (MG-3594) are merged on the base branch. F8 reuses F1's check and F5's song-workspace
  `project_id` convention.
- Edits keep note ids, as the workspace's edit paths do today. An edit that renumbers notes shows up as deletes plus
  inserts, which is still exact.
- Lane 32 and the refusal at 33 are MG-3580..3584 behaviour. Chart dialects have fixed lane tables (at most 27), so
  this stage tests lane-list changes through refusals, not a 33rd lane.
- MG-3589's stale check, F3 patches and the role tables use this result later. They are out of scope here, as is any
  chart text writer.
