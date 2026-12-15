# Feature Specification: 32-lane identity and channel plan wired into export, import and MCP

**Feature Branch**: `feat/proof-d-specs` (implementation: `feat/mg-3588-3592-proof-d`)

**Created**: 2026-12-14

**Status**: Draft

**Input**: Proof D, part 4. Work deferred to step D by two amendments:
`specs/3582-mg-3582-channel-allocation-at-export/amendments/001.md` S1 ("Wiring them [planChannels, portSongs,
declareLanes] into the CLI, studio and MCP export, and setting Track::sourcePort and Track::sourceChannel when a MIDI
file is imported (MG-3584's replay of source routes), is step D work") and
`specs/3580-mg-3580-stable-lane-ids/amendments/001.md` L1 ("Other MCP tools' track fields accepting id:<n> is step D
work"). Rules: Codex d40c4f92a section 3 ("Stable IDs, duplicate-safe names, independent locks, empty lanes and
optional source routing ... Preserve routing for parity. Allocate GM channels at export, sharing only compatible state and
notes. Split unsafe exports across files or ports. Exercise all 32 through edit, lock, reopen and export.")

## What the code does today

- MG-3580..3584 add stable lane ids, empty lanes and 32-lane layouts, a channel plan (`planChannels`, `portSongs`) with
  sharing only between compatible lanes and a `export.channels.needs_ports` refusal, independent lane locks and a 32-lane
  round-trip test. All are library functions with tests; no product path calls them.
- Export writes each track's document channel. A song with more than 16 melodic lanes, or two incompatible lanes on one
  channel, exports with clashing channels without warning.
- MIDI import does not record where a track came from (port and channel), so a re-export cannot replay it.
- Only `evaluate.metrics`, `score.notes` and `evolve.search` accept `id:<n>` for a track; other MCP tools match tracks by
  name, which is ambiguous when two lanes share a name.

## Clarifications

### Session 2026-12-14

Answered with the recommended option (autonomous run; reversible lead defaults).

- Q: Does every export run the channel plan, or only songs that need it? → A: Every export runs it. The plan keeps each lane's document channel whenever it is free or shared only with a compatible lane, so a song without clashes gets exactly its document channels and its file is byte-identical; a test pins every existing export golden.
- Q: Is "keep source routes" on by default? → A: On by default when at least one lane has a source route (an imported file), off otherwise; the person can turn it off, and the export report says whether it was on.
- Q: How are the files of a multi-port export named, in every front end? → A: `<name>-port1.mid`, `<name>-port2.mid`, ... in the folder of the chosen output name, the same rule in the CLI, the studio and MCP (MCP writes them only under its existing export grant and returns their names).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a song with up to 32 lanes without channel clashes (Priority: P1)

The person exports a 32-lane AI-written song. Lanes that can share a channel do; the rest get their own. When the lanes
need more than one port, the person chooses one file per port or is told which lanes clash; nothing is exported with
silent clashes.

**Why this priority**: AI-written songs use up to 32 lanes (Codex section 3); a silent clash corrupts the music.

**Independent Test**: Export the 32-lane fixture from the CLI, the studio and MCP with one and with two ports allowed.

**Acceptance Scenarios**:

1. **Given** a song whose lanes fit 16 channels with their document channels and no clash, **When** it is exported,
   **Then** the file is byte-identical to the export before this feature.
2. **Given** a 32-lane song and one port allowed, **When** it is exported, **Then** either every lane is placed with only
   compatible sharing and the shares are listed in the export report, or the export is refused with
   `export.channels.needs_ports` naming the lanes that did not fit, and no file is written.
3. **Given** the same song and two ports allowed (`--ports 2` on the CLI, a "Split across files" choice in the studio, a
   `ports` argument in MCP), **When** it is exported, **Then** one file per port is written with that port's lanes, ids,
   names and locks, and the report lists the route of every lane.
4. **Given** an export report, **When** it is read, **Then** each lane's port, channel and whether it shares or replays
   its route are named.

---

### User Story 2 - Re-export an imported MIDI file with its routes (Priority: P1)

A MIDI file is imported; each track records its source port and channel. On export with "keep source routes", each lane
goes back to its source route, so parity tools compare like with like.

**Why this priority**: "Preserve routing for parity" (Codex section 3); proof A's byte-identity must hold through the
studio.

**Independent Test**: Import the funk 002 and industrial 035 delivered MIDI files, export with routes kept, compare.

**Acceptance Scenarios**:

1. **Given** a MIDI import, **When** the tracks are read, **Then** each records its source port (0 for a single-port file,
   the port meta when present) and the channel of its first channel event; a track with no channel event records none.
2. **Given** routes kept, **When** the song is exported, **Then** each lane with a route uses it exactly, and the
   canonical hash equals the imported file's.
3. **Given** a source that put two incompatible lanes on one port and channel, **When** exported with routes kept,
   **Then** both are replayed exactly and the report lists the share; **When** exported with routes off, **Then** the plan
   separates them.
4. **Given** an imported track whose channel the person then changes, **When** the song is exported with routes kept,
   **Then** that lane is planned on its new channel and its old route is not replayed.

---

### User Story 3 - MCP tools name lanes by id (Priority: P2)

An MCP client addresses a lane as `id:<n>` in every tool that takes a track, so two lanes named "Guitar" are never
confused.

**Why this priority**: Proof D's MCP and AI verbs address lanes by id; names alone are ambiguous at 32 lanes.

**Independent Test**: For each MCP tool with a track field, call it with `id:<n>` of the second of two same-named lanes.

**Acceptance Scenarios**:

1. **Given** two lanes named "Guitar", **When** any MCP tool with a track field is called with `id:<n>` of the second,
   **Then** it acts on that lane only, except the plan tools, which refuse it as `lane.ambiguous` (FR-006); the first lane
   is never changed.
2. **Given** a name shared by two lanes, **When** a tool is called with the bare name, **Then** it is refused as
   ambiguous (`lane.ambiguous`), naming both ids; a unique name still works as before.
3. **Given** `id:<n>` for an id not in the song, **Then** `lane.unknown`.

---

### User Story 4 - Declare lanes for a new 32-lane song (Priority: P2)

Creating a song from an AI-written chart or a layout declares its lanes (id, name, role, empty or not) so empty lanes
survive edit, lock, save, reopen and export.

**Independent Test**: Create the 32-lane layout through the studio and CLI, leave three lanes empty, save, reopen, export.

**Why this priority**: Empty lanes are part of parity (proof A lists "ordered tracks including empty lanes").

**Acceptance Scenarios**:

1. **Given** a 32-lane layout with three empty lanes, **When** the project is saved and reopened, **Then** all 32 ids,
   names, empty lanes and locks are unchanged.
2. **Given** the same song, **When** exported, **Then** the empty lanes appear as empty tracks in their order.

### Edge Cases

- More than 16 drum-role lanes on one port: they cannot all share channel 10; `export.channels.needs_ports`.
- A document channel outside 0..15: `export.channels.invalid`, no file.
- A song of more than 32 lanes: allowed by the plan (the 256-track read limit stays); the report says how many ports.
- Two ports requested for a song that fits one: one file is written and the report says one port was used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The MIDI-file export of each front end (CLI `export FILE --out OUT.mid`, studio File > Export MIDI file...,
  MCP `export.midi`) MUST place channels with the channel plan; a song that already fits its document channels without a
  clash MUST export byte-identically to before (all existing export goldens and the proof A corpus unchanged). The bundle
  export (`export --dir`, studio Export bundle) and production MIDI (`midi-export`) are out of scope and keep their
  document channels; `--ports` and `--no-source-routes` with `--dir` are usage errors (rationale: amendment 001 A6).
- **FR-002**: When the lanes need more ports than allowed, export MUST be refused with `export.channels.needs_ports`
  naming the lanes, and MUST write no file.
- **FR-003**: The number of ports MUST be choosable (CLI `--ports N`, studio "Split across files", MCP `ports`), default 1;
  with N > 1 one file per used port is written.
- **FR-004**: Every export MUST produce a report listing each lane's port, channel, shared and replayed flags and the
  shares; the CLI prints it, the studio shows it, MCP returns it.
- **FR-005**: MIDI import MUST record each track's source port and channel; an export with "keep source routes" MUST
  replay them exactly, also where the source put two lanes on one port and channel (the share is listed in the report;
  amendment 001 A8). A lane whose channel was changed after import no longer matches its source channel and MUST be
  planned like a lane without a route.
- **FR-006**: Every MCP tool with a track field MUST accept `id:<n>`; a bare name shared by two or more lanes MUST be
  refused (`lane.ambiguous`); an unknown id MUST be refused (`lane.unknown`). Two exceptions (amendment 001 A2, A4): in
  `export.lanes` a bare `part` name keeps its MG-3540 meaning (every part with that name goes to the lane) and is not
  refused when shared, while `id:<n>` there names exactly one part and is never read as a part's name or number; the plan
  tools (`arrangement.apply`, `generator.apply`, `rhythm.apply`) refuse `id:<n>` of a track whose name another track
  shares with `lane.ambiguous`, because the plan knows tracks by name only. The other lane is never changed.
- **FR-007**: Songs created from a layout or an AI chart MUST declare their lanes so empty lanes keep their ids, names,
  order and locks through edit, save, reopen and export.
- **FR-009**: "Keep source routes" MUST default on when at least one lane has a source route and off otherwise, and
  the report MUST say whether it was on.
- **FR-010**: Multi-port exports MUST be named `<name>-port<N>.mid` (N from 1) beside the chosen output name in every
  front end; when only one port is used the plain chosen name is kept; MCP writes them only under its export grant.
- **FR-008**: Lane ids and locks MUST be unchanged by the channel plan and by splitting across ports.

### Key Entities

- **Lane route**: lane id, port, channel, shared, replayed.
- **Export report**: routes, ports used, shares, refusal if any.
- **Source route**: imported port and channel per track.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 changed bytes in existing export goldens and the 400 proof A rebuilds.
- **SC-002**: 0 files exported without source routes that have two incompatible lanes on one port and channel (with
  routes kept a file reproduces its source, FR-005).
- **SC-003**: The 32-lane fixture keeps 32 of 32 ids, names, empty lanes and locks after edit, lock, save, reopen and
  export from each of CLI, studio and MCP.
- **SC-004**: 100% of MCP tools with a track field accept `id:<n>` (checked by a registry test).

## Assumptions

- The plan's rules (compatibility, sharing, drum channel) are MG-3582's; this feature only calls them.
- "Source port" of a single-port file is 0; port metas are read when present.
- The studio's export dialog gains one choice ("Split across files when needed"); default off.
