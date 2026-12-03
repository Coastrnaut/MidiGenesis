# Feature Specification: MG-622 Anti-gaming guards

**Feature Branch**: `feat/mg-622-anti-gaming-guards` (spec directory `622-mg-622-anti-gaming-guards`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-622 Anti-gaming guards: Add calibrated melody target bands (stepwise motion, interval entropy, range) as default guard objectives and an optional gate-pass requirement in evolve_search, evolve_refine and evolve_rank (research EP-5). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: On the cookbook sweep the top lead per genre has interval entropy at least 0.5; the evolve_search winner passes the gate (the lofi i22 case); the 0.75 stepwise ceiling is a soft alarm; guards are on by default and can be turned off explicitly; band sources recorded. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead found two ways the evolution tools reward degenerate melodies (docs/lab/engineering-plan.md EP-5):

- **Cookbook sweep** (docs/lab/engine-cookbook.md, finding 1; docs/lab/cookbook/): ranked "more is better" on
  melody metrics, the top leads were L-system and cellular-automaton engines (`lsys_dragon_turns`): motif recurrence
  0.96 and stepwise 0.95 but interval entropy 0.31 and half the range — repetitive stepwise noodling.
- **MCP trial** (docs/lab/mcp-trial.md, lofi_rain_study): the `evolve_search` winner i22 (`contour_flat`) read "in
  band" on every objective, yet section B2 had become an A4/G4 oscillation with 25 instead of 55 notes, and the song
  still failed the hard gate (a BASS note below the instrument range). Song-wide melody metrics diluted the damaged
  section. Proposal P9: optionally require gate pass and add guard objectives by default.

This feature adds versioned, sourced melody guard bands to the three ranking/search tools (`evolve.search`,
`evolve.refine`, `evolve.rank`) and an optional gate-pass requirement. It is the engine layer of EP-5; the research
register row is docs/round5/research/song-craft-register.md (MG-622).

## Clarifications

### Session 2026-12-03

Autonomous run (lead rule): documented reversible defaults, not owner approvals. No owner blocker identified (no
spend, no provider, no release).

- Q: Should a hard guard remove an individual from a search, or only lower its rank? → A: In `evolve.search` it rejects the individual (same path as a rejected transaction, counted in the budget, named in `no_candidate`), because a stored candidate is what agents act on; in `evolve.rank` (read-only, reports every version) it demotes the version below all eligible ones and marks `eligible: false`; in `evolve.refine` it refuses only states that add a new hard finding.
- Q: Which melody is guarded in a search, the whole song line or the regenerated region? → A: The regenerated region of each melodic gene (track notes inside the gene's section or bar range), because the i22 case shows song-wide metrics dilute one damaged section; song-level guard objectives are added to the ranking on top. Rank and refine use song-level guards from the metric values (refine adds the region when a melodic track is named).
- Q: How is "the cookbook sweep top lead per genre" demonstrated without the research scripts' CLI loop? → A: An in-process measuring tool (`melody_guard_sweep`, test tools) regenerates the cookbook's lead sweep (15 presets, every enabled lead engine, seeds 1-3, metrics averaged per engine) and ranks each genre's lead engines with "more is better" melody objectives (motif recurrence, stepwise) with guards on and off; the log is evidence. A reduced CTest (3 presets, 6 engines incl. `lsys_dragon_turns`, seed 1) asserts the same property on every run.
- Q: How is the lofi i22 case reproduced when the trial's exact request was not recorded? → A: lofi_rain_study fixture, MELODY gene on B2 with `contour_flat` among the strategies; tests check (1) with guards on no stored candidate violates a hard region guard, (2) with `require_gate` and only the melody gene nothing is stored (`gate.range` named), (3) with `require_gate` and BASS genes on B1 and B2 (`bass_octave`) the stored winner passes `evaluate.gate`. Whether a guards-off run reproduces an oscillation is measured and reported, not asserted.
- Q: What does `guards: false` restore, and do existing fixtures change? → A: Pre-feature ranking/lineage/score semantics exactly; responses gain a descriptive `guards` block and `gate_passed`, and the input schemas gain `guards`/`require_gate`, so the MCP tool catalog and the interop `tools/list` expected files change; each changed file is listed with old/new SHA-256 in the evidence. No evolution output fixture with stored hashes exists for these tools (checked), so no musical fixture hash changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A search cannot crown a degenerate melody (Priority: P1)

An AI agent (in-app role, Claude Code over MCP) runs `evolve.search` to regenerate a melody section. Without asking
for anything extra, individuals whose regenerated melody region collapses into a trill or oscillation (low interval
entropy) or sweeps across more than three octaves are rejected with a named guard code, and the remaining ones are
ranked with the guard bands as additional objectives. The agent sees which guards fired.

**Why this priority**: The search is the most effective single tool (mcp-trial) and the one that was gamed.

**Independent Test**: Run the search on a fixture with a melody gene whose strategies include a trill-producing
engine; no stored candidate violates a hard guard on the regenerated region; the rejected individuals carry a
`evolve.guard.*` code; the same request with guards off can store the degenerate individual.

**Acceptance Scenarios**:

1. **Given** a melody gene whose regenerated region has interval entropy below 0.5, **When** guards are on (default), **Then** that individual is rejected with code `evolve.guard.interval_entropy` and never stored.
2. **Given** the same request with guards explicitly off, **When** it runs, **Then** the result equals the pre-feature behaviour (same lineage, ranking and stored candidate revisions as without this feature).
3. **Given** a regenerated region with stepwise ratio above 0.75 but otherwise in band, **When** guards are on, **Then** the individual is accepted and carries a soft alarm `evolve.guard_alarm.stepwise_ceiling`; it is not rejected.

---

### User Story 2 - The search winner passes the gate when asked (Priority: P1)

An agent improving the lofi corpus song asks `evolve.search` to require gate pass. Every individual whose result
fails the hard gate is rejected with the gate's error code; every stored candidate passes the gate; if none passes,
nothing is stored and the error lists the gate codes. Without the requirement, each stored candidate still reports
whether it passes the gate.

**Why this priority**: The trial's winner failed the gate silently (i22).

**Independent Test**: lofi_rain_study fixture: (a) require gate with only a melody gene → no candidate, error names
`gate.range`; (b) require gate with melody gene plus BASS genes on the failing sections → the stored winner passes
`evaluate.gate`.

**Acceptance Scenarios**:

1. **Given** lofi_rain_study and `require_gate: true` with genes that cannot repair the BASS range error, **When** the search runs, **Then** nothing is stored and the error names `gate.range`.
2. **Given** lofi_rain_study, `require_gate: true` and genes that also regenerate BASS in B1 and B2, **When** the search runs, **Then** the stored winner passes the hard gate (checked independently with `evaluate.gate`) and its regenerated melody region passes the hard guards.
3. **Given** any search, **When** it stores candidates, **Then** each stored entry reports `gate_passed`.

---

### User Story 3 - Rankings put guard-passing versions first (Priority: P2)

An agent ranks the project and its candidates with `evolve.rank` on "more is better" melody objectives. Versions whose
melody has interval entropy below 0.5 are listed after every version that passes, each with its guard findings, and
the guard bands are added as objectives. With `require_gate`, versions failing the gate are also listed last.

**Why this priority**: Rankings feed the agent's choice; the cookbook showed "more is better" picks L-system leads.

**Independent Test**: Cookbook-style sweep: per genre preset, rank the lead-engine variants with gaming objectives;
the top entry's interval entropy is at least 0.5 with guards on, and below 0.5 for at least one genre with guards off.

**Acceptance Scenarios**:

1. **Given** candidates with interval entropy 0.31 and 0.6, **When** ranked with guards on, **Then** the 0.6 one is ranked above the 0.31 one whatever the user objectives, and the 0.31 one shows `eligible: false` with its guard finding.
2. **Given** the cookbook sweep presets with a lead role, **When** the lead variants are ranked with guards on, **Then** the top lead per genre has interval entropy ≥ 0.5.
3. **Given** guards off, **When** ranked, **Then** the order equals the pre-feature library ranking.

---

### User Story 4 - Refinement does not trade melody health for score (Priority: P2)

`evolve.refine` adds the guard objectives to its score and refuses any accepted state that introduces a hard guard
violation the start state did not have; with `require_gate`, every accepted state passes the gate (a start state that
fails the gate is refused with the gate codes).

**Independent Test**: Refine a fixture region with guards on; the best state has no new hard guard finding; with
`require_gate` on a gate-failing start the tool errors with `mcp.evolve.gate_failed` naming the gate codes.

**Acceptance Scenarios**:

1. **Given** a start with no hard guard finding, **When** refined with guards on, **Then** the best state has no hard guard finding.
2. **Given** guards off, **When** refined, **Then** results equal the pre-feature behaviour.
3. **Given** `require_gate: true` and a gate-failing start, **When** refined, **Then** the call fails with `mcp.evolve.gate_failed` and lists the gate codes.

---

### User Story 5 - Bands are explained and sourced (Priority: P3)

Every response of the three tools carries a `guards` block naming the guard version, whether guards and the gate
requirement are on, each band (measure, bound, reject or alarm, source) and each guard objective (metric, band,
source). The bands are documented in a design note with their evidence and limits (heuristic until calibrated).

**Independent Test**: Every band and guard objective in the core table has a non-empty source that names a register
source ID or a docs/lab file; the design note lists the same values (checked by a test).

**Acceptance Scenarios**:

1. **Given** any call of the three evolve tools (guards on or off), **When** it succeeds, **Then** the response carries
   a `guards` block with version `mg.melody_guards.v1`, the guards and gate-requirement flags, and every band and guard
   objective with its source.
2. **Given** the core guard table, **When** the core check `core.melody_guards` runs, **Then** every band and
   objective has a non-empty source, and the design note `docs/round5/research/anti-gaming-guards.md` lists exactly
   the same bands and objectives with the same values and states that they are heuristic, not judgements of musical
   quality.
3. **Given** a design note row whose value differs from the core table, **When** the core check runs, **Then** it
   fails naming that band or objective.

### Edge Cases

- Region with fewer than 8 melodic intervals: measures are reported as unknown and no hard guard fires (too little material); the note-count alarm can still fire.
- Gene on a non-melodic track (bass, pad, drums): no region guard applies; reported as not applicable.
- Region emptied entirely by regeneration (0 notes where there were notes): note-count alarm fires; entropy unknown.
- No melody line in the song (metric unknown): song-level guards report unknown; nothing is demoted.
- All individuals rejected by guards or gate: `mcp.evolve.no_candidate` names each rejection code with its count; nothing stored.
- A start state already violating a hard guard in refine: allowed (refinement may repair it); only new violations are refused.
- Guard objectives together with user objectives exceed the user objective cap (8): guard objectives are added on top and do not count against the user cap.
- Deadline expiry: unchanged semantics (`replay.deterministic` false).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core (Qt-free) MUST define a versioned guard table `mg.melody_guards.v1`: hard bands (reject) — interval entropy ≥ 0.5, range ≤ 36 semitones in a regenerated region; soft bands (alarm) — stepwise ratio ≤ 0.75 (region and song), range ≤ 24 semitones (region; song scope: `melody.range_usage` < 1, i.e. under two octaves), regenerated-region note count ≥ 0.5 × before; hard entropy floor applies to region and song scope; guard objectives (target bands) — `melody.interval_entropy` 0.5..0.85, `melody.stepwise_ratio` 0.6..0.75, `melody.range_usage` 0.4..0.9. Every entry MUST record its source.
- **FR-002**: The core MUST measure a melody region (track notes in a tick range, highest note per onset) with the same formulas as the `melody.stepwise_ratio` and `melody.interval_entropy` metrics and the range in semitones; equality with the metric values on a whole lead track MUST be tested.
- **FR-003**: `evolve.search` MUST, with guards on (default), check each accepted individual's regenerated regions of melodic tracks (lead, winds, brass) against the hard bands and reject violators with `evolve.guard.<measure>`; record soft alarms per individual; and rank with the user objectives plus the guard objectives.
- **FR-004**: `evolve.search` MUST accept `require_gate` (default false); when true, an individual whose result fails the hard gate (locks checked against the opened project) is rejected with the gate's first error code; every stored entry MUST report `gate_passed`.
- **FR-005**: `evolve.rank` MUST, with guards on, add the guard objectives, evaluate song-level guards from the metric values, and order eligible versions (no hard guard finding; gate passed when `require_gate`) before ineligible ones, keeping the library order within each group; each entry MUST report `eligible`, `guard_findings` and `gate_passed`.
- **FR-006**: `evolve.refine` MUST, with guards on, add the guard objectives to its score/objective vector and refuse accepted states with a hard guard finding (song-level, plus the region when a melodic track is named) that the start state did not have; with `require_gate`, refuse states failing the gate and refuse a gate-failing start with `mcp.evolve.gate_failed`.
- **FR-007**: All three tools MUST accept `guards` (boolean, default true); `guards: false` MUST reproduce the pre-feature outputs except for the added descriptive `guards` block (and `gate_passed` fields), which state that guards are off.
- **FR-008**: Each response MUST contain a `guards` block: version, enabled, require_gate, the bands with sources and the guard objectives with sources.
- **FR-009**: The guard values and sources MUST be documented in docs/round5/research/anti-gaming-guards.md, citing existing register sources and docs/lab evidence, stating the bands are heuristic until calibrated (no new listening claims).
- **FR-010**: A measuring tool MUST run the cookbook-style lead sweep in process (presets with a lead role, lead engines, seeds 1-3) and report, per genre, the top lead and its interval entropy with guards on and off; the log is saved as evidence.

### Non-functional Requirements

- **NFR-001**: Core stays Qt- and network-free; guard code lives in mg_core (evolution); MCP tools call it.
- **NFR-002**: Deterministic: same request and seed give the same lineage, rejections and stored revisions.
- **NFR-003**: Hard caps unchanged (population ≤ 16, generations ≤ 8, evaluations ≤ 64); guard checks are counted inside the same evaluations.
- **NFR-004**: No existing fixture is silently changed: every changed fixture/expected file (MCP interop tool lists, tool catalog) is listed with old and new hashes in the evidence.
- **NFR-005**: Notes and texts say these are guards on symbolic metrics, not judgements of musical quality.

### Non-goals

- No change to the hard gate itself (MG-618 owns gate reasons) or to metric definitions (MG-623) or to the melody line selection (EP-20).
- No new metrics in the catalogue; no listening; no calibration study (bands are heuristic, labelled as such).
- No guard UI in the studio; no change to CLI commands.
- No user-defined custom bands over MCP in this feature (the core accepts a custom table; MCP exposes on/off only).

### Error States

- `mcp.evolve.no_candidate` with rejection counts including `evolve.guard.*` and gate codes.
- `mcp.evolve.gate_failed` (refine with `require_gate` on a gate-failing start), listing gate codes.
- Existing errors (`mgl.tx.stale_revision`, `mcp.evolve.region`, `mcp.evolve.unknown_strategy`, `mcp.evaluate.unknown_metric`) unchanged.

### Data Ownership

- The guard table is owned by the core evolution module (versioned constant); tools only read it.
- Candidates are created only through the existing workspace transaction path; guards never write anything.

### Key Entities

- **Guard band**: measure, direction (floor/ceiling), bound, level (reject/alarm), scope (region/song), source.
- **Guard objective**: metric id, target band, weight, source.
- **Guard finding**: band id, code, level, scope label, measured value, bound, message.
- **Guard report**: passed (no reject finding), findings, measured scopes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the cookbook-style sweep, for every genre preset with a lead role, the top-ranked lead (guards on) has interval entropy ≥ 0.5.
- **SC-002**: On lofi_rain_study with `require_gate`, the stored search winner passes the gate and its regenerated melody region passes every hard guard.
- **SC-003**: A region with stepwise ratio above 0.75 produces an alarm, never a rejection (tested).
- **SC-004**: With `guards: false`, search lineage and stored revisions, ranking order and refine scores equal the pre-feature results (golden digests recorded before implementation).
- **SC-005**: 100% of guard bands and objectives have a recorded source; the design note matches the core table.

## Assumptions

- "Calibrated" in the plan means bands taken from the research evidence (EP-5, cookbook, metric registry typical bands); they are not yet calibrated on a corpus — stated as such.
- Melodic roles for region guards: Lead, Winds, Brass (monophonic melody carriers); others are not guarded.
- MG-621 (predecessor, melody engines) is not required: guards act on whatever engines produce. Built before MG-621 is recorded (divergence note).
- MG-618 may change gate diagnostics; this feature only reads `passed` and the first error code.
