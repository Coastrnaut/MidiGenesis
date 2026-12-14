# Feature Specification: Channel allocation at export

**Feature Branch**: `feat/mg-3580-3584-lane-identity`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Lead brief group 1b, from Codex steer/codex d40c4f92a, "32 is a feature beside A": "Keep the original route for exact replay ... Defer fresh routing to each output adapter. Integration MGL reuses 15 melodic channels only on opt-in, drums on 10 ... Core validates 0-15 and SMF writes the low four bits ... For portable single-port GM, share only compatible patch, controller and note lifetimes. Offer split files when unsafe. Two ports cover 30 independent melodic channels, 32 require three. Never silently wrap."

## What exists today

Read at integ/build-1000 1ca4de95a.

- Each track stores one MIDI channel (0..15, validated in the core); the MIDI writer writes the low four bits of it.
- MGL gives melodic tracks without CHANNEL the free channels 1..16 without 10 and refuses a 16th melodic track (`mgl.arr.too_many_tracks`) unless the plan says CHANNELS REPEAT; then channels repeat with one warning (`mgl.arr.channel_conflict`), whether or not the shared tracks are compatible.
- Two tracks on one channel with different instruments, controllers or bends change each other's sound in a General MIDI player, and two notes of one key from different tracks on one channel end each other early. Nothing at export checks this.
- A track has no record of where it came from (original port and channel) for exact replay.

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (build-1000 rules).

- Q: When are two lanes "compatible" for one channel? → A: Same instrument, the same list of controller, bend, pressure and program-change events (same ticks, same values), and no two notes of the same key whose sounding times overlap. Drums lanes on the drum channel follow the same rule. An empty lane is compatible only when its instrument and controllers match too, since its program change is still written.
- Q: Which channel does a lane get when it can keep its own? → A: Its document channel when that channel is free on the first port, or shared compatibly; otherwise the first free channel; then the first compatible share; then the next port. So a song whose document channels are already safe (MGL's 15 melodic channels, drums on 10) exports exactly as today.
- Q: How many ports may an export use? → A: The caller says (default 1). A song that needs more is refused (`export.channels.needs_ports`) with the number of ports or files it needs and the first lane that did not fit; nothing is wrapped silently.
- Q: What is a source route and when is it used? → A: An optional original port (0-based) and channel (0..15) per lane, saved with the song only when set. With "replay source routes" on, a lane with a source route keeps it exactly (for parity with the delivered MIDI), and the other lanes are placed around it.
- Q: In which order are lanes placed, and where do replayed source routes go? → A: With replay on, lanes with a source route are placed first, exactly; then every other lane in song order by the rule above, treating the replayed lanes' channels as taken (a share with a replayed lane follows the same compatibility rule). Without replay, all lanes in song order. The plan is a pure function of the song and the options (same input, same plan).
- Q: Which ports are counted as "needed" in the refusal? → A: The number of ports the same rule would use if any number were allowed (at most 32 lanes need at most 32 ports), so the message is exact.
- Q: Is this wired into the CLI and the studio export now? → A: No. This feature delivers the plan and the per-port songs in the export library; wiring a command or menu touches the shared CLI and MCP catalogues and goes to the integration lane through the lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A 32-lane song exports without hidden channel clashes (Priority: P1)

**Why this priority**: today 32 lanes on 16 channels silently change each other's instruments in a GM player.

**Independent Test**: 32 lanes with different instruments; plan with 1, 2 and 3 ports.

**Acceptance Scenarios**:

1. **Given** 30 melodic lanes with 30 different instruments, **When** the channels are planned with 2 ports, **Then** every lane has its own channel, 15 per port, none on channel 10.
2. **Given** 32 such lanes, **When** planned with 2 ports, **Then** it is refused with `export.channels.needs_ports` saying 3 ports are needed; with 3 ports every lane has its own channel.
3. **Given** a plan over 3 ports, **When** the per-port songs are made, **Then** each holds only its lanes, in song order, with the planned channels, the same IDs, names and locks.

### User Story 2 - Sharing only when safe (Priority: P1)

**Why this priority**: GM files for one port must stay portable when lanes truly are interchangeable (doubled parts).

**Independent Test**: pairs of lanes that differ in one respect.

**Acceptance Scenarios**:

1. **Given** 17 melodic lanes where lanes 16 and 17 have the same instrument, no controllers and no overlapping same-key notes as lanes 1 and 2, **When** planned with 1 port, **Then** lane 16 shares lane 1's channel and lane 17 lane 2's, and the plan lists both shares.
2. **Given** the same but lane 16 has a bend, **When** planned with 1 port, **Then** it is refused (needs 2 ports).
3. **Given** the same but lane 17 plays a note of the same key while lane 2's note still sounds, **When** planned with 1 port, **Then** it is refused.

### User Story 3 - Today's songs keep their channels (Priority: P1)

**Independent Test**: an MGL-like song (drums on 10, 15 melodic distinct channels).

**Acceptance Scenarios**:

1. **Given** a song whose lanes have distinct document channels and drums on 10, **When** planned, **Then** every lane keeps its document channel, one port, no share.
2. **Given** a CHANNELS REPEAT song whose repeated lanes are compatible, **When** planned with 1 port, **Then** they share as written.

### User Story 4 - Exact replay of the original routing (Priority: P2)

**Independent Test**: lanes with source routes on 2 ports.

**Acceptance Scenarios**:

1. **Given** lanes with source routes (port, channel), **When** planned with replay on, **Then** each keeps exactly its source route, even where two share a channel.
2. **Given** a song with source routes, **When** saved and reopened, **Then** the routes are kept; a song without them is saved byte for byte as before.

### Edge Cases

- A document channel outside 0..15: the song is invalid already (core validation); the plan refuses it (`export.channels.invalid`).
- No lanes: an empty plan, one port.
- A drum lane that is not compatible with the first drum lane on a port: the next port's drum channel.
- A source route with a port above the allowed ports: refused (`export.channels.needs_ports`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export library MUST plan a port (0-based) and channel (0..15) for every lane, given a number of allowed ports (default 1), without changing the song.
- **FR-002**: Drum and percussion lanes, and lanes already on the drum channel in the document, MUST get the GM drum channel (index 9); other lanes never get it.
- **FR-003**: Two lanes MUST share a port and channel only when they are compatible (Clarifications); every share MUST be listed in the plan with both lanes' labels.
- **FR-004**: A lane MUST keep its document channel when that is free or compatible; otherwise the order of the Clarifications applies.
- **FR-005**: When the lanes do not fit the allowed ports, the plan MUST be refused with `export.channels.needs_ports`, naming the ports needed and the first lane that did not fit; it MUST NOT wrap.
- **FR-006**: The export library MUST make one song per port from a plan: only that port's lanes, in song order, with planned channels, everything else unchanged.
- **FR-007**: A lane MAY carry a source route: both a port (0..255) and a channel (0..15). It is saved only when set; a saved route with a missing or out-of-range part makes the song unreadable (`schema.range`), so half a route never exists. With replay on, the plan MUST keep it exactly.
- **FR-008**: A planned channel MUST always be within 0..15, so the four-bit SMF channel equals the plan.

### Key Entities

- **Channel plan**: per lane its port, channel and whether it shares; the number of ports used; the list of shares.
- **Source route**: a lane's original port and channel.

## Success Criteria *(mandatory)*

- **SC-001**: 30 independent melodic lanes fit 2 ports, 32 need 3 (0 lanes share a channel).
- **SC-002**: In every planned export, 0 pairs of lanes on one channel differ in instrument, controllers or have clashing notes, except replayed source routes.
- **SC-003**: Songs whose document channels are already safe keep 100% of their channels.
- **SC-004**: Songs without source routes are saved byte for byte as before.

## Assumptions

- Tests written and compiled, not run (build-1000).
- Wiring into `midigenesis export`, the studio menu or MCP export goes to the integration lane via the lead.
- The chart reader (MG-3570) sets source routes from the pipeline's port/channel data if it has them.
