# Feature Specification: Regeneration stream isolation test (MG-3051)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3051: "New capability workspace-locks: substream-isolation-test. Renamed track regenerates same notes; explicit reseed changes them; planted run where it does not hold (test must reject)." One acceptance sentence (AC-1, source row CX012-0012).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Which regeneration options are covered? → A: The basic arm (no context, motif or listening options) for FR-003; the rename cases (FR-001) are also run with the context arm on, since the context it reads is notes, not names. Options that deliberately read other tracks are outside FR-003 (FR-001, FR-003).
- Q: How is "the same notes" compared? → A: Fresh notes per track as (start, duration, pitch, velocity) multisets sorted by start then pitch; note ids are not compared (FR-001).
- Q: What does the planted name-keyed regeneration do? → A: A test-local copy of the request whose stream key is built from the track name instead of the track id; the oracle (notes equal across the rename) must fail on it (FR-004).

### Session 2026-12-23

- Q: Does the musician undo the rename, and is the two-track request one of the rename cases? → A: (reader acac, requirements.md #6) no undo of the rename: the musician regenerates, undoes that regeneration (the rename stays) and regenerates again with the same seed; SC-001 gains a fifth case, two tracks regenerated in one request with one renamed. The empty checklists/isolation.md is removed (requirements.md is the checklist).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Renaming a track does not change what regeneration writes (Priority: P1)

The musician regenerates bars 5 to 8 of the bass, renames the bass track "Low end" (and the section "Verse 1"), undoes that
regeneration (the rename stays), and regenerates the same bars again with the same seed. The fresh notes are exactly the same as before the
rename: a name is a label, not part of the music's identity.

**Why this priority**: "renamed track regenerates same notes" of the acceptance sentence.

**Independent Test**: Regenerate a planted song's bass bars 5-8 with seed 7; rename the track and the section; regenerate with
seed 7 again: both results are equal note for note. A planted regeneration whose stream is keyed by the track name gives
different notes and is rejected by the oracle.

**Acceptance Scenarios**:

1. **Given** a song and a regeneration of one track's bars with a seed, **When** the track and the section are renamed and the same regeneration is repeated, **Then** the fresh notes are identical (start, length, pitch, velocity).
2. **Given** two tracks regenerated in one request, **When** only one of them is renamed, **Then** both tracks' fresh notes are unchanged.

---

### User Story 2 - Only an explicit new seed changes the notes (Priority: P1)

When the musician asks for a different version with a new seed, the fresh notes change; asking again with the old seed brings
the old notes back. Regenerating one track does not change the stream another track would get.

**Why this priority**: "explicit reseed changes them" of the acceptance sentence, plus the isolation the feature is named for.

**Independent Test**: Seeds 7 and 8 give different bass notes; seed 7 again gives the first notes back. Regenerating bass alone
and bass with drums gives the same bass notes.

**Acceptance Scenarios**:

1. **Given** a regeneration with seed 7, **When** it is repeated with seed 8, **Then** at least one fresh note differs; **When** repeated with seed 7, **Then** the notes equal the first result.
2. **Given** a regeneration of the bass alone and one of the bass together with the drums (same seed and bars), **When** the bass notes are compared, **Then** they are identical.

### Edge Cases

- A rename to a name another track had before: the notes still follow the track, not the name.
- A rename that changes only letter case or spacing: same notes.
- A track whose recorded engine was changed: not a rename; the notes may differ, and this test does not cover it.
- If the test finds that a name affects the notes, the regeneration route is fixed so it does not, and stored projects replay unchanged (their notes were written already; only new regenerations are affected).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Regenerating the same bars of the same tracks with the same seed MUST give identical fresh notes before and after renaming the tracks and sections.
- **FR-002** (AC-1): A different explicit seed MUST give different fresh notes (at least one fresh note differs) for a planted song whose bass engine draws from its stream; the test fails loudly if the two seeds give equal notes, so the case is never vacuous; repeating the first seed MUST give the first notes back.
- **FR-003**: In the basic arm (no context, motif or listening options), the fresh notes of one track MUST NOT depend on which other tracks are regenerated in the same request.
- **FR-004** (AC-1): The test MUST include a planted name-keyed regeneration that the oracle rejects (its notes change on rename).
- **FR-005**: Any product change made because of a finding MUST leave stored projects and their notes unchanged and keep the existing regeneration tests passing.

### Key Entities

- **Regeneration result**: the fresh notes per track for one request (tracks, bars, seed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 rename cases (one track renamed; track and section renamed; the same with the context arm on; two tracks swapping names, which also covers a case-only rename of one of them; two tracks regenerated in one request, one renamed) give identical notes (test `backlog.mg_3051.ac01_renamed_track_same_notes`).
- **SC-002**: Seeds 7 and 8 differ, seed 7 repeats exactly, and the bass alone equals the bass with drums (test `backlog.mg_3051.ac01_explicit_reseed_changes_notes`).
- **SC-003**: The planted name-keyed regeneration is rejected by the oracle in 1 of 1 (test `backlog.mg_3051.ac01_planted_name_keyed_stream_rejected`), and the existing regeneration tests still pass.

## Assumptions

- The route under test is the library's scoped regeneration used by the develop-idea panel and the MCP context route; the MGL compile route is already covered by its own rename test.
- Engines are the native, offline ones; no provider is used.
