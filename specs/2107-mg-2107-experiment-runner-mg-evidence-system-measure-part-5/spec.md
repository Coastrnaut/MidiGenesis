# Feature Specification: The Region Lock panel and the studio lock commands give the same locks

**Feature Branch**: `feat/g005-runner` (ledger id MG-2107)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-2107 AC-5: A golden test shows that adding and removing a region lock in the Region Lock
panel and with studio lock add and studio lock remove give the same lock state. Test
backlog.cap_0492c.ac01_region_lock_panel_cli_golden [fail: The panel has a map entry but the matching CLI command is
missing or gives a different state.]"

## Background

The studio's Region Lock panel (MG-443) adds a region lock over a section, over a track for some bars, over the chords of
some bars, over the notes of a track for some bars, or over a free bar range, and removes the selected lock. The headless
`studio lock add --kind region` (MG-689) only takes a free bar range (with optional tracks), so four of the panel's five
kinds have no command at all, and the CLI-GUI parity map (MG-732) lists `lock add`, `lock remove` and `lock list` as
`cli_only`, as if no window action reached them (research finding R-IDEA-40610). Nothing proves the panel and the
commands produce the same locks.

## Clarifications

### Session 2026-12-19

Autonomous defaults (reversible decisions; nobody was asked).

- Q: What is "the same lock state"? → A: The list of region locks stored in the song, field by field: id, start and end
  tick, tracks, protected kinds, scope and reason (what `studio lock list` returns under `regions`), after each add and
  after each remove.
- Q: How does the CLI express the panel's other kinds? → A: `studio lock add --kind region --scope SCOPE`, with SCOPE one of
  section, track, chord, note, range (default range, so every existing call is unchanged); `--section LABEL` for section;
  `--start-bar A --end-bar B` (0-based, end exclusive) for the other four; `--tracks ID,...` required for track and note,
  optional for range, refused for section and chord; `--reason` required.
- Q: How do the panel's 1-based inclusive bars map? → A: Panel bars "from N to M" are CLI `--start-bar N-1 --end-bar M`;
  the golden test uses that mapping and the map entry says so.
- Q: What does the parity map say after the change? → A: `lock add` and `lock remove` become `seam` entries naming the
  region-lock functions both reach, with the panel's file as the GUI hop; `lock list` stays `cli_only` (the panel shows a
  list but has no export of it).
- Q: Where does the golden run? → A: In one offscreen test program: the panel on a studio document and the CLI on an
  in-memory song workspace built from the same song, compared after every step. No provider, no network.
- Q: Does the new `scope` parameter reach every surface built from the command catalogue (JSON schema, MCP tool, generated
  interface reference)? → A: Yes; the catalogue entry is the one source, and any generated reference that lists the
  parameter is regenerated with the repository's generator (not hand-edited).
- Q: How is the panel driven in the golden, by clicking or by calling its methods? → A: By setting its form widgets (scope,
  section, bars, track, reason) and pressing its Add and Remove buttons offscreen, exactly as a person would.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every panel lock has a matching command with the same result (Priority: P1)

A musician who locks part of a song in the panel, and a script that does the same with `studio lock add` and `studio lock
remove`, end with the same locks in the song.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: CTest `backlog.cap_0492c.ac01_region_lock_panel_cli_golden`.

**Acceptance Scenarios**:

1. **Given** the same planted song (two sections, two tracks, chords) open in the panel and in a song workspace, **When** a
   section lock is added in the panel and with `studio lock add --kind region --scope section --section chorus`, **Then**
   the stored region locks are equal.
2. **Given** the same, **When** each of track, chord, note and range locks is added both ways with the same bars, tracks and
   reason, **Then** after each add the stored locks are equal (five scopes, five equal states).
3. **Given** the five locks on both sides, **When** each is removed in the panel and with `studio lock remove --kind region
   --lock ID`, **Then** after each removal the stored locks are equal, ending with none.
4. **Given** the parity map, **When** the parity check runs, **Then** `lock add` and `lock remove` are `seam` entries whose
   GUI hop is the Region Lock panel and whose CLI hop is the studio lock command, both reaching the same functions.

---

### User Story 2 - Wrong combinations are refused with nothing written (Priority: P2)

**Acceptance Scenarios**:

1. **Given** `--scope track` without `--tracks`, or `--scope section` with a bar range, or an unknown scope, **When** the
   command runs, **Then** it is refused (exit 7, the lock-error code) and the song is unchanged.

### Edge Cases

- An unknown section label: refused, nothing written (the existing section lookup message).
- Two sections with one name: the existing "Chorus, bar 17" form selects one (MG-3561).
- A bar range outside the song: refused with the region code (region.bad_range).
- Existing calls without `--scope`: unchanged (range).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lock add --kind region` MUST accept `--scope section|track|chord|note|range` (default range) and add
  the same region lock the panel adds for that scope, through the same region-lock functions.
- **FR-002**: Section scope MUST take `--section LABEL` (resolved like `--kind section`) and refuse bars or tracks; track and
  note MUST require `--tracks`; chord MUST refuse `--tracks`; every scope except section MUST require `--start-bar` and
  `--end-bar`.
- **FR-003**: `studio lock remove --kind region --lock ID` MUST remove the lock the panel's remove removes for that id
  (unchanged behaviour, covered by the golden).
- **FR-004**: The command catalogue and its parameter schema MUST list `scope` (enum) and the docs reference for `studio
  lock add` MUST describe it.
- **FR-005**: The parity map MUST mark `lock add` and `lock remove` as `seam` with the Region Lock panel as GUI hop and a
  golden case each in the parity check's own golden mode; `lock list` stays `cli_only` (the panel has no list command);
  the parity map check and its golden mode pass.
- **FR-006**: The golden test MUST compare the stored region locks (id, start, end, tracks, kinds, scope, reason) after each
  of five adds and five removes; any difference fails it.
- **FR-007**: Offline: no provider, no network; the panel runs offscreen.

### Key Entities

- **Region lock**: id, start and end tick, tracks, protected kinds, scope, reason.
- **Lock surface map entry**: a parity-map row tying a panel action to a studio command.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10 of 10 compared states (five adds, five removes) are equal.
- **SC-002**: All five panel scopes have a command form (5 of 5).
- **SC-003**: Each planted wrong combination is refused with the song unchanged (3 of 3).

## Assumptions

- The panel is not changed; the commands are extended to match it.
- `lock list` stays CLI-only in the map; listing in the panel is presentation of the same data.
