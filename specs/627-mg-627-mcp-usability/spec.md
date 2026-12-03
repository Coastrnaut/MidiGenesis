# Feature Specification: MCP usability

**Feature Branch**: `feat/mg-627-mcp-usability` (spec dir `specs/627-mg-627-mcp-usability`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-627 MCP usability: Add a section activity map, the named failing gene, a styles list, consistent track ids, per-track metric scope, compact outputs, score labels and roman numerals in score_harmony, and review the degenerate calibrated bands (research EP-19, MCP P12). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: A scripted primed agent improves a corpus song in at most 8 MCP calls, where improving means a named guard moves into its band with the gate still passing; each output change has a contract test. Preserve existing functionality and approved Round 4 decisions."

## Audience (plain language)

This feature is for the people and AI agents who use MidiGenesis through its MCP tool interface. In plain words: an
agent should be able to find out which styles exist and where each instrument plays, measure one instrument in one
part of a song, read results whose labels say what they mean, and fix a weak spot in a song in a handful of steps
instead of dozens. The tool and field names in this spec are the product surface that agents see (like menu names in
an app), not internal code; no internal function or class is named as a requirement.

## Context and evidence

- Research EP-19 (`docs/lab/engineering-plan.md`) and the MCP-only trial (`docs/lab/mcp-trial.md`, proposals P4-P8,
  P10-P12): a cold agent needed 11-30 MCP calls per corpus song, mostly because of discovery problems, while a primed
  agent was estimated to need about 7-9. Quoted problems: style names not discoverable (`unknown style 'pop'`); no tool
  lists which sections a track plays in (`mgl.tx.inactive_section`); `mcp.evolve.no_candidate` does not name the
  failing gene; track ids in gate diagnostics use another base than `score.summary`; melody metrics are song-wide only;
  `evaluate.metrics` full output is ~25k tokens and `evolve.search` ~10k tokens; objective satisfaction scores are
  labelled `value` like metric values; `score.harmony` returns `"roman":""` for every chord; calibrated bands for
  `harmony.cadence_strength` (0..0.02) and `melody.leap_recovery` (0..0.02) are degenerate.
- Already delivered by predecessors (not repeated here): MG-618 lists every gate range error with the track name and
  0-based `track_index`; MG-622 added guard bands and `require_gate` to the search; MG-626 added
  `evolve.refine_keep`, `mgl.compile_candidate` and documented transaction operations.
- Predecessor MG-626 is merged into main but not yet recorded in the ledger; this feature builds on it (divergence
  note in plan.md). Other Round 5 features edit `src/mcp` concurrently (MG-623, MG-625, MG-630); edits to shared files
  stay minimal and localized.

## Clarifications

### Session 2026-12-03

Resolved autonomously (owner rule: routine reversible decisions use documented defaults; no invented approvals; no
owner blocker found: no spend, credentials, release or destructive operation is involved).

- Q: Are existing output fields renamed or removed (for example `value` → `score`), or only added to? → A: Only
  added to. Every existing field keeps its name and meaning; new fields sit beside them and the tool descriptions
  mark `value` (objectives) as the satisfaction score kept for compatibility. Output schemas list new fields as
  optional or required only where they are always present. No tool version bump is needed because no existing
  consumer reading old fields breaks.
- Q: Is compact output opt-in or the new default? → A: Opt-in (`compact: true`); default output is unchanged so
  existing clients and goldens keep working.
- Q: Which bar numbering does the metric scope use? → A: The score bar numbering of `score.notes`,
  `score.sections` (`start_bar`) and `score.harmony` (1-based, bar 1 = the score's first bar). Using `section` is the
  recommended form; evolve gene bars (MGL bar numbering) are unchanged and reported as given.
- Q: How is the acceptance demonstrated and what counts toward 8 calls? → A: A Qt-free CTest program drives the real
  MCP server with a fixed, deterministic call script over a copy of a corpus song in a temporary workspace root:
  `workspace.open_session`, `workspace.list_projects`, `workspace.open_project`, `score.summary`, `evaluate.metrics`
  (lead scope, style, ids, compact), `evolve.search` (lead track in the sections it plays in, target band objective,
  compact, require_gate), `evaluate.metrics` on the stored candidate, `evaluate.gate` on the candidate. Every call
  from opening the session to the gate counts (8); `workspace.close_session` is cleanup and not counted. It is
  labelled a scripted agent, not a model run; no real model or provider is used.
- Q: What makes a calibrated band degenerate and what happens then? → A: Degenerate when `band_high - band_low <=
  2 × margin + 1e-9` with the calibration band margin 0.02 (the 10th and 90th percentiles coincide). The fit then comes from the advisory
  range (`fit_source: advisory`, `band_degenerate: true`); band numbers stay in the output. The calibration data in
  `mg_core` is not changed (fixture hashes unchanged); the review lists the affected style/metric pairs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A primed agent improves a corpus song in a few calls (Priority: P1)

An AI agent (Claude Code over MCP, or an in-app role) that knows the workflow opens a corpus song, sees in one call
which sections each track plays in, measures the lead track against a style's calibrated band, regenerates the lead
in the sections where it plays with a search aimed at that band, and checks that the stored candidate now lies inside
the band and still passes the hard gate. It does this in at most 8 MCP calls with no failed call.

**Why this priority**: it is the research acceptance (EP-19) and the reason for every other item.

**Independent Test**: a deterministic scripted sequence of MCP calls (no model) over the real server and a corpus
song: before, the named metric is outside its calibrated band for the lead track; after, inside; gate passes on the
candidate; calls counted.

**Acceptance Scenarios**:

1. **Given** a corpus song and a style with a calibrated band, **When** the scripted agent runs open session, list
   projects, open project, score summary, scoped metrics, search, scoped metrics on the candidate and gate, **Then** the
   named metric's fit moves from below/above to within, the gate passes, no call fails and the total is at most 8.
2. **Given** the same script run twice, **Then** the candidate revision and the metric values are identical
   (seeded, deterministic).

### User Story 2 - Discover the song and the vocabulary without guessing (Priority: P1)

The agent learns which styles exist (calibrated or advisory), which sections each track plays in, and track
positions that agree across tools, so it never sends a style, section or track that will be refused.

**Independent Test**: contract tests on `score.summary`, `score.sections`, the styles list and the unknown-style
error.

**Acceptance Scenarios**:

1. **Given** a song whose LEAD is silent in INTRO, **When** the agent asks for the score summary, **Then** the LEAD
   entry lists the sections it plays in (not INTRO) and its 0-based index and stable track id.
2. **Given** the score sections list, **Then** each section lists the tracks that play in it.
3. **When** the agent asks for the styles list, **Then** every style accepted by `evaluate.metrics` is listed once with
   whether it has calibrated bands, how many, and how many of them are degenerate.
4. **Given** an unknown style, **Then** the refusal points to the styles list.
5. **Given** a metric diagnosis of a track slice, **Then** the slice names the track and uses the same 0-based index as
   `score.summary` and the gate.

### User Story 3 - Measure one track and one region (Priority: P2)

The agent measures metrics for one track, optionally limited to a section or a bar range, so a defect in one place is
not diluted by the rest of the song.

**Acceptance Scenarios**:

1. **Given** a track and a section, **When** metrics are measured with that scope, **Then** only that track's notes
   starting in that section count and the result states the scope (track, index, bars, note count).
2. **Given** an unknown track, an unknown section, both a section and a bar range, or a reversed bar range, **Then**
   the request is refused with a specific code and nothing is measured.
3. **Given** a scope with no notes, **Then** note-based metrics are reported unknown, never zero.

### User Story 4 - Read results that say what they are (Priority: P2)

Search and ranking objectives are labelled as 0..1 satisfaction scores next to the metric value they came from;
failing searches name the gene; harmony shows roman numerals; compact output is available on request.

**Acceptance Scenarios**:

1. **Given** a search or ranking with objectives, **Then** each objective entry carries `score` (0..1 satisfaction)
   and `metric_value` (the metric's value) and the old `value` field is unchanged; compare objectives carry
   `a_score`/`b_score` and `a_value`/`b_value` next to the unchanged `a`/`b`.
2. **Given** a search where every evaluation is refused, **Then** the refusal names the gene index, its track and
   region and the refusal code with counts; each rejected individual names its gene; each genome entry states its
   region.
3. **Given** chords without stored roman numerals, **Then** `score.harmony` derives them from the key in force at
   the chord and says so (`roman_source`).
4. **Given** `compact: true`, **Then** metrics keep only id, value, confidence, unknown and the fit, and the search omits
   the per-individual lineage (reporting how many were omitted); without it the output is unchanged.

### User Story 5 - Degenerate calibrated bands do not mislead (Priority: P3)

A calibrated band whose calibration values have no spread (for example cadence strength 0..0.02) is marked
degenerate and the fit falls back to the advisory range, so an agent is not pushed to avoid cadences.

**Acceptance Scenarios**:

1. **Given** a style and a metric whose calibrated band is degenerate, **Then** the metric reports
   `band_degenerate: true`, keeps the band numbers for transparency and states the fit from the advisory range
   (`fit_source: advisory`).
2. **Given** a non-degenerate calibrated band, **Then** the output is as before (`fit_source: calibrated`).

### Edge Cases

- Track names repeated in a score: the metric scope uses the first track with the name and reports its index (existing
  tools such as `score.notes` keep their own rule; compiled MGL scores have unique track names).
- A section with zero bars or a track without notes: empty activity lists, not errors.
- Chords whose quality is unknown or whose root lies outside the key: roman stays empty with
  `roman_source: none`; never an invented numeral.
- Key changes: the roman numeral uses the key in force at the chord's bar.
- Compact search that fails: the failure message is the same as without compact.
- A transaction refusal without an operation path: the individual has no gene index (field absent), never a guess.
- Scoped metrics on a candidate: the scope is applied to the candidate's score.
- Journey failure: if the search stores no candidate in band or the gate fails on it, the journey test fails (no
  silent pass); choosing another corpus song or metric is a recorded test-design change, never a relaxed criterion.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** `score.summary` track entries MUST add `index` (0-based position), `id` (stable track id as in gate
  `track_id`) and `active_sections` (labels of sections in which the track has at least one note onset, in section
  order). Existing fields are unchanged.
- **FR-002** `score.sections` items MUST add `active_tracks` (names of tracks with a note onset in the section, in
  track order).
- **FR-003** `mcp.evolve.no_candidate` MUST name, for each refusal code, the gene index, its track and region when
  the refusal can be attributed to a gene; search individuals MUST carry `rejected_gene` when attributable; genome
  entries MUST carry their region (`section` or `from_bar`/`to_bar`).
- **FR-004** A read-only `metrics.styles` tool MUST list every style `evaluate.metrics` accepts, with `calibrated`
  (bool), `calibrated_metrics`, `degenerate_bands` (with `degenerate_metric_ids`) and `advisory_metrics`; the unknown-style refusal MUST name the tool.
- **FR-005** `evaluate.diagnose` flagged slices MUST add `track_name` and keep `track` as the 0-based index used by
  `score.summary` (`-1` for non-track slices), documented as such.
- **FR-006** `evaluate.metrics` MUST accept an optional scope: `track` (name), and either `section` (label) or
  `from_bar`/`to_bar` (1-based score bars as in `score.notes`); the result MUST include a `scope` object. Errors
  (code → JSON pointer of the refused input): `mcp.evaluate.unknown_track` → `/track`,
  `mcp.evaluate.unknown_section` → `/section`, `mcp.evaluate.scope` (section and bars together, or reversed bars) →
  empty pointer (the request as a whole, since two fields conflict); the existing `mcp.evaluate.unknown_style` keeps
  `/style`. Bars outside 1..100000 are refused by the input schema before the tool runs. Without a scope the output is
  unchanged except for `scope` stating the whole song.
- **FR-007** `evaluate.metrics` and `evolve.search` MUST accept optional `compact` (default false). Compact metrics
  keep `id`, `value`, `confidence`, `unknown` and the style fit (`fit`, `fit_source`, band fields; the advisory range only
  when no style is given) and omit the descriptors and prose (`family`, `kind`, `version`, `raw`, `units`, `explanation`,
  `direction`); compact search returns an empty `individuals` list and `individuals_omitted`.
  The result states `compact`.
- **FR-008** Objective entries in `evolve.rank` (`values`) and `evolve.search` (`objectives`) MUST add `score` and
  `metric_value`; `evaluate.compare` objectives MUST add `a_score`, `b_score`, `a_value`, `b_value`. Existing fields
  stay (backward compatible).
- **FR-009** `score.harmony` MUST fill `roman` from the key in force at the chord when the stored numeral is empty and
  the chord can be named, and add `roman_source` (`score`, `derived` or `none`).
- **FR-010** `evaluate.metrics` MUST mark a calibrated band degenerate when its width is no more than twice the
  calibration margin (the calibration values have no spread) and then interpret the fit from the advisory range,
  reporting `band_degenerate`. The review of the degenerate bands MUST be documented with the list of affected
  style/metric pairs.
- **FR-011** Every output change MUST have a contract test; the regenerated tool catalog and MCP interop goldens MUST
  come from actual server output.
- **FR-012** A deterministic scripted journey MUST demonstrate the acceptance (≤ 8 calls, named metric into its band,
  gate passing on the candidate) and MUST be labelled scripted, not a model run.

### Non-functional Requirements

- **NFR-001** Core stays Qt-free and network-free; all new code is in the MCP toolservice layer or tests.
- **NFR-002** All tools stay read-only except the existing candidate writes of `evolve.search`; nothing is written to
  disk; locks, base revisions and permissions are unchanged.
- **NFR-003** Result size limits (256 KiB) and page bounds stay; compact output is smaller than the default output for
  the same request.
- **NFR-004** Determinism: same request, same target, same result.
- **NFR-005** No per-role in-app tool subset changes (MG-611 sets unchanged) unless needed; `metrics.styles` is not
  added to any role subset in this feature.
- **NFR-006** Human control and privacy: no tool gains a new capability or grant; candidates stay temporary session
  candidates that only the person promotes; outputs carry no file paths, credentials or user data beyond the score
  facts the existing tools already return.
- **NFR-007** Accessibility: there is no UI change (no keyboard or visual surface); tool outputs identify tracks and
  sections by name and index, never by colour or position alone.
- **NFR-008** Evidence: build and test logs, the journey line (song, metric, before/after, calls, gate) and the
  source revision are kept under `.autonomy/evidence/MG-627/`; the scripted agent is never described as a model run.

### Non-goals

- No new metrics, no calibration-set change, no change to the guard bands of MG-622, no change of style band values.
- No real model runs, no listening claims; metric movement is not a quality judgement.
- No gate behaviour change (MG-618 owns it).

### Key Entities

- **Section activity map**: per track the section labels where it plays; per section the tracks that play.
- **Metric scope**: track, region, resolved bars and note count applied to a measurement.
- **Style entry**: style name, calibrated or advisory, band counts.
- **Objective entry**: metric id, satisfaction score 0..1, metric value.

### Data ownership

- Scores and candidates stay owned by the session workspace (MG-185); this feature only reads them, except that
  `evolve.search` keeps storing candidates through the existing transaction path.
- Calibration data stays owned by `mg_core` analysis; the MCP layer only interprets it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

Each outcome is stated as something an observer can see in the tool results, independent of how it is built.

- **SC-001** An agent that knows the workflow improves a corpus song in at most 8 tool calls with zero failed calls:
  one named measurement of the lead instrument moves from outside to inside its style's expected range, and the
  song still passes the hard quality check afterwards.
- **SC-002** Every visible output change listed in FR-001..FR-010 is checked by an automated test that fails when the
  change is missing (100% coverage of the list).
- **SC-003** Asking for compact results returns at most half as much text as the default answer for the same full
  set of measurements.
- **SC-004** Everything that worked before still works: all existing tool checks pass, and the recorded sample
  conversations differ only in the list of available tools.

## Assumptions

- The 8-call count covers the improvement journey from opening the session to the gate; closing the session is
  cleanup and not counted (the research trial also listed session open/list/close separately).
- "Named guard" means a named metric with a calibrated, non-degenerate style band read through `evaluate.metrics`
  `fit`; MG-622 melody guards must also hold (search guards on, no guard rejection of the kept candidate).
- Roman numerals are root-and-quality numerals relative to the key's tonic and scale degrees (inversions not shown).
