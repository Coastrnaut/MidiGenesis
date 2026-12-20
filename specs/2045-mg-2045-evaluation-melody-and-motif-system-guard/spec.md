# Feature Specification: A shared motif needs the same rhythm and the same intervals (MG-2045)

**Feature Branch**: `feat/w1-metrics-research`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-2045 AC-1 (source CAP-0461, owner-started 2026-12-19 "run the features from research"): require a pitch
match for a shared motif; a rhythm-only match is not reported as a shared motif. Research's binding ruling
`MidiGenesis-tmp/research-r/g019-rulings.md` (MG-2045 section): the target is the shared-motif list of `score motifs`
(CLI, and MCP `score.motifs`); shared means the rhythm matches and the pitch-interval sequence also matches, so a
transposed copy counts; engineering lists any catalogue metric that reads that list, and a reader is versioned.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: What is the JSON shape of one shared entry? → A: `{offsets: [ticks], durations: [ticks], intervals: [semitones],
  parts: [{track, start, first_pitch, transposition}]}`, parts in track order, transposition = first_pitch minus the
  first part's first_pitch.
- Q: Does a shared entry need the figure only once per part? → A: Yes: one occurrence per part is enough; each part
  lists its first place only.
- Q: In which order are entries listed and how are duplicates of the same figure merged? → A: Entries are keyed by
  (offsets, durations, intervals); merged into one entry; ordered by the earliest start over their parts, then by key.
- Q: Can a caller switch off the pitch requirement? → A: No: the interfaces have no such switch; only the planted test
  turns the step off through a test-only option of the analysis function, to prove the step matters.
- Q: Does the MCP `score.motifs` page parameter page the shared list? → A: No: paging applies to `items` (the stored
  motif definitions) as before; `shared` is the bounded list (at most 64, `shared_truncated` flag) of the shown score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only real shared motifs are listed (Priority: P1)

A musician (or an AI role inspecting the score) asks which motifs two parts share, for example the hook the lead plays
and the bass answers a fourth lower. Today the score's motif listing shows only the stored motif definitions and plan
themes; nothing tells which figures two parts actually share. The listing gains a shared-motif list: a figure counts as
shared between two parts only when its rhythm (onset offsets and durations) and its interval sequence both match, so a
transposed copy counts and a figure that only shares the rhythm does not.

**Why this priority**: it is the whole of AC-1.

**Independent Test**: `backlog.cap_0461.ac01_require_pitch_match_shared_motif` plants two lanes with the same rhythm
and a different interval sequence (not shared) and two lanes with the same rhythm and the same intervals transposed +5
(shared, transposition 5 reported). Its planted failure runs the same report with the pitch step skipped and shows the
rhythm-only pair would then be reported, so the test proves the step is what keeps it out.

**Acceptance Scenarios**:

1. **Given** two pitched parts playing the same 4-note rhythm with different interval sequences, **When** the shared
   list is computed, **Then** it is empty.
2. **Given** two parts where the second plays the first one's 4-note figure +5 semitones with the same rhythm, **When**
   the shared list is computed, **Then** one shared motif lists both parts, its rhythm and intervals, and the second
   part's transposition +5.
3. **Given** the planted report with the pitch step skipped, **When** computed on the rhythm-only pair, **Then** the
   pair is reported (the planted failure), which the test requires.
4. **Given** the MCP tool `score.motifs` and the CLI command `studio melody motifs`, **When** called on the shared
   song, **Then** each output carries the same shared list.

### User Story 2 - No metric moves (Priority: P1)

**Independent Test**: `core.metrics_identity_w1` keeps every metric value byte-identical; the spec lists the readers of
the shared list (none), so no metric is versioned.

### Edge Cases

- A figure is 4 consecutive notes of a part's melody line (highest note at each onset, duration > 0), the shortest
  figure the motif discovery already uses.
- Parts are pitched tracks that are not drums or percussion; drum parts never share motifs.
- A figure repeated inside one part is not a shared motif (that is motif discovery's job); sharing needs two parts.
- The same figure shared by three parts is one entry listing all three parts.
- Overlapping figures: every 4-note window is tested; the list keeps distinct (rhythm, intervals) figures, each with its
  parts and first place per part, ordered by the earliest start tick of the entry, ties broken by offsets, then
  durations, then intervals (lexicographic).
- Output is bounded: at most 64 shared figures, with a `shared_truncated` flag.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared-motif list MUST report a 4-note figure as shared between two or more parts only when, in each
  part, a window has the same onset offsets from the window's first note, the same durations and the same interval
  sequence (consecutive pitch differences).
- **FR-002**: Each shared entry MUST give the rhythm (offsets and durations in ticks), the interval sequence, and per
  part the track index, the first place's start tick, its first pitch and its transposition relative to the entry's
  first part.
- **FR-003**: A rhythm-only match (same offsets and durations, different intervals) MUST NOT be reported.
- **FR-004**: MCP `score.motifs` MUST return the list under `shared` with the flag `shared_truncated`, beside its existing
  fields, which keep their content; the CLI `studio melody motifs --json` MUST return the same list under `shared` and
  the same flag (`shared` empty and the flag false when one `--track` is chosen).
- **FR-005**: Readers: no catalogue metric reads this list. The motif- and hook-related metrics
  (`melody.motif_recurrence`, `longform.theme_recurrence`, `song.hook_recurrence`, `song.hook_distinctiveness`, the
  development family and the V4 `hook_development` terms) read the melody line, stored motif tags or their own figure
  searches, never `score.motifs`; so no metric id is versioned and every metric value stays byte-identical.
- **FR-006**: The list is read-only, deterministic and offline: the same song gives byte-identical output.

### Key Entities

- **Shared motif**: rhythm, interval sequence, and two or more parts with their first place and transposition.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The rhythm-only pair is absent and the transposed pair is present with transposition +5 in 100% of runs.
- **SC-002**: The planted pitch-step-skipped report lists the rhythm-only pair (the planted failure is caught).
- **SC-003**: 0 metric values change; the MCP and CLI outputs carry the identical `shared` list.

## Assumptions

- `score motifs` in the ruling names the MCP tool `score.motifs`; the CLI counterpart is `studio melody motifs`, the
  command that already lists a song's motifs (there is no separate `score motifs` CLI command).
- Adding the `shared` key is an additive output change: existing keys and their order stay, so readers of the old keys
  are unaffected; the tool's schema pin and the generated catalogs are regenerated as usual.
