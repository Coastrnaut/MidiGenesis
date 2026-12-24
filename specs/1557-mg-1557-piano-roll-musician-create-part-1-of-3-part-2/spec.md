# Feature Specification: MG-1557 A seed that changes only the rhythm is reported

**Feature Branch**: `spec/mg-1557-seed-pitches` (spec ahead; built later)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Ledger MG-1557 ("piano roll, musician: create (part 1 of 3) (part 2: pitched engine (seed))"). AC-2: merged into CAP-0181 AC1, no separate acceptance; test backlog.cap_0181.ac01_engine_seed_sensitivity_reported [fail: Seed changes only rhythm; pitches identical.].

## What is there at 5a4c65af3e (refute first)

- MG-1543 built the CAP-0181 AC1 test (tests/core_standalone/seed_note_check.cpp, registered at tests/generators/CMakeLists.txt:304-305). Every pitched engine gets a seed note, shown by the CLI engine description (`seed_note=`, src/cli/main.cpp:1701) and the MCP generator description (`seed_note`, src/mcp/tools/generator_tools.cpp:307).
- The note comes from a measurement that compares the whole notes of seeds 1 and 2 (src/generators/catalog.cpp:1002-1007). An engine whose seed moves only the rhythm and leaves the pitches as they were counts as seed-sensitive and gets no note.
- So the ledger's failure case ("Seed changes only rhythm; pitches identical") passes the test today. The ask is open.

## Clarifications

### Session 2026-12-23

- Q: Report or force? → A: Our reading (reversible default): report. No engine is changed; a pitched engine whose seeds 1 and 2 give the same pitch sequence on the catalogue fixture, while the notes differ, gets the seed note "seed leaves the pitches unchanged (measured: seeds 1 and 2 give the same pitch sequence on the catalogue fixture)".
- Q: What is "the same pitch sequence"? → A: The pitches of all notes in start order (ties broken by pitch), per track, equal for both seeds. Timing, length and velocity are ignored.
- Q: Should the note say "rhythm only"? → A: No: "seed leaves the pitches unchanged", which stays true when a seed changes velocities or lengths instead of starts.
- Q: How does it combine with a declared policy? → A: As the existing notes do: a declared seed-independent engine keeps its declared note; a declared seed-limited engine gets the measured text followed by "; declared seed-limited: <reason>"; an engine that refuses the fixture keeps "seed effect unknown".
- Q: How is US1 AS4 decided when no built-in engine changes only rhythm? → A: (reader acac, seed-note.md CHK010, requirements.md #13) the check prints which built-in engines are rhythm-only; if none is, the command-line check shows the existing note unchanged and the new text is proved at the function; the spec then claims no command-line output of the new text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A musician sees when a seed will not change the melody (Priority: P1)

A musician who asks an engine for another seed to get a new melody is told, in the engine's description, when a seed only moves the rhythm.

**Independent Test**: the CAP-0181 AC1 test over every built-in pitched engine, plus a planted engine; and the engine description through the command line.

**Acceptance Scenarios**:

1. **Given** a planted lead engine whose seed shifts note starts and keeps every pitch, **When** its seed note is made, **Then** it reads "seed leaves the pitches unchanged (measured: ...)".
2. **Given** a built-in pitched engine whose seeds change pitches, **Then** its seed note stays empty as today.
3. **Given** a built-in engine that today gets "seed-independent (measured ...)", **Then** its note is unchanged.
4. **Given** the command-line description of an engine that changes only rhythm, **Then** it prints `seed_note=seed leaves the pitches unchanged (...)`. If no built-in engine is rhythm-only, the command-line check shows the existing note unchanged and the new text is proved at the function; the spec claims no command-line output of the new text.
5. **Given** a planted copy of the measurement that compares whole notes (today's), **Then** scenario 1 fails.

### Edge Cases

- Seeds that change both pitches and rhythm: empty note (seed-sensitive).
- Seeds that change only velocities or lengths: the pitches are equal, so the same note applies; it names the pitches, not the rhythm, so it stays true.
- An engine with several tracks: every pitched track's pitch sequence must be equal for the note to apply.

## Requirements *(mandatory)*

- **FR-001**: A pitched engine whose seeds 1 and 2 give different notes but the same pitch sequence on the catalogue fixture MUST get the seed note of the Clarifications.
- **FR-002**: Every other seed note (declared, measured independent, unknown, limited) MUST stay as today, word for word.
- **FR-003**: The CAP-0181 AC1 test MUST fail on the ledger's failure case: a planted rhythm-only engine with an empty note.
- **FR-004**: The command-line engine description MUST print the new note (user's way); the MCP description carries it through the same function.

### Key Entities

- **Seed note**: one line of text per engine, derived from its declared policy and two measured runs.

## Success Criteria *(mandatory)*

- **SC-001**: the planted rhythm-only engine gets the new note; the planted copy with today's measurement is caught.
- **SC-002**: 0 changes to the seed notes of built-in engines except those the measurement finds rhythm-only, each listed in the test output.

## Assumptions

- Reading confirmed only as our default; the lead may rule "force pitch change" instead, which would be a generator change under a new id.
- The note is a display text; no stored record or generated song changes. Qt-free, offline. Size: about 1.5 h.
