# Feature Specification: Song and album guide (MG-640)

**Feature Branch**: `feat/mg-640-song-album-guide` (spec directory `640-mg-640-song-and-album-guide`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-640 Song and album guide: Write the user guide chapter on making a full song and an album with Claude, Qwen and the offline engines (stages, guards, budget, blind listening), generated from the catalogues the tests check. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Every step names a reachable command or tool; the docs check passes; no musical-quality claims. Preserve existing functionality and approved Round 4 decisions."

**Round 5 context**: research proposal set `docs/lab/engineering-plan.md` and the production strategy
`docs/lab/production-strategy.md` (stages S0-S8, S1.5 lint, album bible, arc, blind listening). Predecessor MG-639
(build cache) is in progress in another slot; a guide has no dependency on it (divergence note below).

## Clarifications

### Session 2026-12-03

Answered autonomously with documented, reversible defaults (Round 5 agent rule; no owner approval is implied).

- Q: How does the checker tell which text names a command, an MCP tool, a metric or a preset? → A: By fixed
  markup: commands are code spans or `$ ` lines starting with a product tool name; MCP tools are code spans of a
  name in the MCP tools list form (`snake_case` with a known group prefix) or listed in the generated block; metric
  ids are code spans of the form `family.name`; presets are code spans following the word "preset". Only code spans
  are checked, so prose stays free.
- Q: What counts as a "step" that must name a reachable command or tool? → A: Every `### ` heading inside the
  sections "One song" and "An album"; each must contain at least one checked command or MCP tool before the next
  heading.
- Q: Where do the live catalogues come from when the test runs? → A: From the Release build: `midigenesis` usage
  texts (no arguments, `mgl`, `judge`, `listen`), `midigenesis_ws` usage and `album` usage, `tools/list` of
  `midigenesis_mcp` and `midigenesis_ws_mcp` over stdio, the metric catalogue written by the metric tool, and
  `midigenesis presets`. The checker never builds anything; a missing tool is a usage error (exit 2), never a pass.
- Q: How is "generated from the catalogues" satisfied without regenerating prose? → A: A fenced reference block
  between `<!-- mg640:generated:start -->` and `<!-- mg640:generated:end -->` lists every tool, metric and preset the
  chapter names with its live catalogue description; `--write` regenerates it and the check fails when it is stale.
- Q: Are there owner blockers? → A: None for the guide. Real runs (MG-642) remain blocked on a new owner spend
  cap; the guide only states that.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Make one full song, stage by stage (Priority: P1)

A person who has MidiGenesis installed wants to make one full-length song as MIDI with Claude, local Qwen and the
offline engines. They open one guide chapter and follow it from brief to exported files: brief and song spec, plan
with hook (MGL), offline lint, compile, measure, critique and revise, select by blind listening, export. Every stage
tells them which command, studio action or MCP tool performs it, which guard it must pass and who (Claude, Qwen,
offline, the person) does the work.

**Why this priority**: the song is the unit of everything else (album tracks are songs); without a reachable path
the Round 5 features are invisible.

**Independent Test**: the guide checker parses each song stage and verifies it names at least one command or MCP
tool that exists in the live command line usage or MCP tool list; a stage without one fails the check.

**Acceptance Scenarios**:

1. **Given** the guide, **When** the checker reads stage S0..S8, **Then** each stage names at least one reachable
   command or tool and the checker reports 0 defects.
2. **Given** a guide copy whose stage names a command that the CLI does not offer (for example `mgl lintify`),
   **When** the checker runs, **Then** it reports an unknown-command defect naming the line.
3. **Given** the guide, **When** a reader looks up any guard (gate, lint, metric band), **Then** the metric ids
   named exist in the live metric catalogue.

---

### User Story 2 - Make an album from a bible (Priority: P2)

The person wants an EP or album: an album bible (motifs, harmonic signature, palette, tempo band, key set), a track
list sequenced by the arc template, per-track production with the song stages, album checks (arc, motif
recurrence, curves) and export of the folder with its manifest.

**Why this priority**: the album layer (MG-629/MG-630) exists in main but is only described as a command table; the
chapter ties it to the song stages.

**Independent Test**: the checker verifies every `midigenesis_ws album ...` sub-command and option in the chapter
against the live `album` usage text.

**Acceptance Scenarios**:

1. **Given** the album section, **When** the checker runs, **Then** every album sub-command and flag named exists in
   the live usage output.
2. **Given** a copy that names a flag the album command does not accept, **When** the checker runs, **Then** it
   reports an unknown-option defect.

---

### User Story 3 - Spend, consent and listening rules stated correctly (Priority: P2)

Before any provider is used the person needs to know what is sent, what is reserved, what happens on failure and
how quality is judged: offline default, consent before the first request, budget reservation before sending, no
silent fallback, no silent switch between remote providers, no automatic resend of uncertain requests, metrics as
guards, blind A/B by the owner as the only quality judgement, judge both orders.

**Why this priority**: incorrect safety wording would contradict CLAUDE.md and the Round 4 owner amendment.

**Independent Test**: the checker requires each policy statement (by a fixed phrase set) and rejects a list of
musical-quality claims.

**Acceptance Scenarios**:

1. **Given** the guide, **When** the checker runs, **Then** all required policy statements are present.
2. **Given** a copy that adds "this produces great-sounding songs", **When** the checker runs, **Then** it reports
   a quality-claim defect.
3. **Given** a copy that drops the no-automatic-resend statement, **When** the checker runs, **Then** it reports a
   missing-policy defect.

---

### User Story 4 - Claude Code over MCP (Priority: P3)

A person using Claude Code (or another MCP host) wants the same stages through the MCP servers: which tools read,
validate, lint, compile to a candidate, measure and gate, and what needs an explicit grant or approval.

**Independent Test**: every MCP tool named exists in the live `tools/list` of `midigenesis_mcp` or
`midigenesis_ws_mcp`.

**Acceptance Scenarios**:

1. **Given** the MCP section, **When** the checker queries both servers, **Then** every named tool exists.
2. **Given** a copy naming a non-existent tool, **When** the checker runs, **Then** it reports an unknown-tool defect.

---

### User Story 5 - Know what is not available yet (Priority: P3)

Features still in progress (MG-633 batch campaigns, MG-636 engine robustness, MG-637 directives, MG-638 register
planner, MG-641 journeys, MG-642 real song check) must be marked as not yet available, never described as working.

**Independent Test**: the checker requires the pending IDs to appear only in the "not yet available" section.

### Edge Cases

- A command exists but only in the Qt workspace tool (`midigenesis_ws`), absent from the Qt-free core build: the
  checker is registered where both tools are built and reports a missing tool as a usage error, not a pass.
- The catalogues change (new metric, renamed tool): the generated reference block becomes stale and the checker says
  so with the regenerate command.
- A metric id mentioned in prose but misspelled: reported as unknown metric.
- A preset id named that does not exist: reported as unknown preset.
- A pending feature merges later: the guide keeps saying "not yet available" until edited; the checker flags it only
  if the ID moves out of the pending section (the lead updates the list at MG-643).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST contain one guide chapter `docs/guides/song-and-album.md` covering the song stages
  S0-S8 (with the S1.5 lint), the album workflow, the MCP route, budget and consent, and blind listening.
- **FR-002**: Every song stage and every album step MUST name at least one reachable command (`midigenesis`,
  `midigenesis_ws`, `midigenesis_mcp`, `midigenesis_ws_mcp`), studio action, or MCP tool.
- **FR-003**: Every command and option named in the chapter MUST exist in the live usage output of the tool and
  sub-command it belongs to.
- **FR-004**: Every MCP tool named MUST exist in the live `tools/list` of one of the two MCP servers.
- **FR-005**: Every metric id named MUST exist in the live metric catalogue; every preset id named MUST exist in the
  live `midigenesis presets` list.
- **FR-006**: The chapter MUST contain a reference block generated from the live catalogues (tools, metrics, presets
  used by the chapter, each with its catalogue description) and the checker MUST fail when it is stale; a `--write`
  mode regenerates it.
- **FR-007**: The chapter MUST state: offline default with no connection before acceptance; recorded consent; budget
  reserved before each request and an owner cap for paid runs; save before send (the reservation is saved before
  anything is sent, and when it cannot be saved nothing is sent); announced (never silent) offline fallback; no silent
  switch between remote providers; no automatic resend of uncertain requests, and reopening a workspace never
  contacts a provider; metrics are guards and descriptors,
  not quality scores; only the owner's blind listening judges quality; the judge asks both orders.
- **FR-008**: The chapter MUST NOT contain musical-quality claims (a fixed list of phrases such as "sounds good",
  "great-sounding", "high-quality music", "better songs", "hit").
- **FR-009**: Pending Round 5 features MUST be named only in a "Not yet available" section.
- **FR-010**: A checker script with a negative self-test MUST be registered as CTest `docs.*` tests; each defect
  class of FR-002..FR-009 has a self-test case that must be detected.
- **FR-011**: The chapter MUST pass the existing `docs.check` (links, `mg-verify` blocks, count markers, removed-model
  rule).
- **FR-012**: Budget figures from the research strategy MUST be labelled estimates, with no measured real result
  claimed (MG-642 is blocked on an owner cap).

- **FR-013**: The chapter MUST state the human-control invariants it relies on: AI and MCP changes arrive as
  candidates or proposals that the person approves; locked tracks, chords and notes are never changed; a change
  prepared against an older revision (song or album) is refused as stale; album changes are the person's only.
- **FR-014**: Studio steps MUST name the menu command (whose keys are listed in the keyboard reference and checked by
  the quickstart guide) so every studio step has a keyboard route; the chapter links to the quickstart instead of
  repeating keys.

- **FR-015**: The chapter MUST tell the reader what happens on the failure paths of each stage: a refused plan (kept
  as a local draft with its reasons), a failed lint or gate (every reason listed), a stale album revision (refused),
  an uncertain provider request (shown as uncertain, never resent automatically), an exhausted budget (refused before
  sending).
- **FR-016**: The "An album" section MUST contain one step (a `### ` heading) for each album step, each naming its
  `midigenesis_ws album` sub-command or other reachable command: create the workspace and the album bible
  (`create`, `album set`, `album show` for the revision token); produce each track with the song stages and add it
  (`album add-track`); sequence the tracks by the arc template (`album sequence`, `--apply`); check the album:
  the arc report (`album check`) and the album metrics, motif recurrence and curves (`album metrics`); listen blind (`listen
  package`, `listen rank`); export the folder with its manifest (`album export`).

### Non-functional requirements

- **NFR-001**: The checker uses the Python standard library only, runs with `python -I`, never contacts a network
  or provider and reads no key files.
- **NFR-002**: Plain language, short sentences, consistent with the existing guides; no AI attribution text.
- **NFR-003**: The checker finishes within 120 seconds on the Release build.

### Non-goals

- No product changes (no src/, no new commands, no MCP tool changes).
- No real provider runs, no listening, no measured quality or cost results.
- No edits to docs/lab/ (research owns it), the ledger or feature-evidence index.
- No screenshots (the studio path is referenced by menu names already checked by the Round 4 quickstart).

### Data ownership

- The chapter and checker belong to engineering (this feature). The lab strategy stays owned by research and is
  cited, not copied. Musical work, budgets and listening sheets stay in the person's workspace and `out/`.

### Key Entities

- **Guide chapter**: the markdown page with stages, album steps, policy statements and a generated reference block.
- **Live catalogues**: CLI usage texts, MCP tool lists, metric catalogue, preset list.
- **Defect**: class, line, detail; the checker prints one line per defect and a summary line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of song stages (9 plus S1.5) and album steps name at least one reachable command or tool.
- **SC-002**: 0 unknown commands, options, tools, metric ids or presets in the chapter on the current build.
- **SC-003**: The negative self-test detects 100% of its seeded defects (at least one per defect class).
- **SC-004**: `docs.check` and all `governance.*`/`docs.*` tests pass on the Release build.
- **SC-005**: 0 musical-quality claims and 0 pending features described as available.

## Assumptions

- Spending figures are the research lead's estimates (production-strategy section 3 and 7.6); they are quoted as
  estimates only.
- The studio path (Compose with AI, Approve plan and generate) is already documented and checked in the quickstart;
  the chapter links to it rather than repeating screenshots.
- The guide describes main at 2c8ff09e (MG-612..MG-632, MG-634, MG-635).
- Divergence: predecessor MG-639 (build cache) is not merged; the guide does not depend on it.
