# Feature Specification: MG-165 MGL corpus

**Feature Branch**: `worktree-agent-aa9a42e42997b4240` (spec directory `165-mg-165-mgl-corpus`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-165 MGL corpus: Create original short exercises and five-minute song plans across genre families. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: All compile, validate and reproduce; no copyrighted fixtures. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: Where does the corpus live and what is pinned? → A: tests/fixtures/mgl/corpus/{songs,exercises}/*.mgl plus
  tests/fixtures/mgl/corpus/corpus.json (`{"version":1,"provenance":...,"entries":[{file, kind, family, purpose, seed,
  midi_sha256}]}`). The fingerprint is SHA-256 of the canonical SMF bytes of `compile(plan, seed)` (`compositionToSmf` +
  `writeSmf`); file bytes are not pinned (CRLF checkouts), the canonical-form check covers content.
- Q: What exactly is "five minutes"? → A: Preview duration (exact time map, MIDI tempo resolution) within 285..315 s; songs
  use 4/4, 3/4 or 6/8 with one tempo; exercises ≤ 8 bars (pickup excluded).
- Q: What does "validate" require? → A: `midigenesis mgl validate` rules: zero errors and zero warnings (notes allowed, e.g.
  unrealized intent); plus formatter canonical form; plus `validateComposition` of the compiled score (part of compile).
- Q: How is "no copyrighted fixtures" demonstrated? → A: Provenance statement per manifest; automated guards: titles unique and
  not in a deny list of ~30 widely known song titles (lowercase comparison), no strings other than COMPOSITION titles, no `//`
  comments naming people, no URLs/paths; theme motif identities (MG-153 `mot1-`) unique within the corpus and distinct from
  every theme identity in the existing fixtures. These are guards, not proof; the honest claim is "original material written
  for this project".
- Q: How are pins updated when an engine legitimately changes? → A: Deliberately, in the same change as the engine, with the
  reason in the commit; the test prints the new fingerprint on mismatch. The CLI also checks one song end-to-end (`mgl
  compile` twice + `compare_files`) so the core-only build covers reproduction through the shipped executable.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Full-length song plans across genre families (Priority: P1)

A composer or an assistant integration needs ready, original plans for complete five-minute pieces in several genre
families (pop, rock, house, lo-fi hip-hop, jazz, ambient, folk, cinematic, latin) to start from, study, or regression-test
the compiler at realistic length. Each plan validates without errors or warnings, lasts about five minutes, compiles, and
reproduces byte-identically for the same seed.

**Why this priority**: The round-2 goal is complete songs; realistic plans are the strongest end-to-end evidence.

**Independent Test**: For every song plan: validate (no errors, no warnings), check duration 285..315 s, compile twice with the
pinned seed and compare with the pinned MIDI fingerprint.

**Acceptance Scenarios**:

1. **Given** a song plan, **When** validated, **Then** it has no errors or warnings and lasts 285..315 seconds.
2. **Given** a song plan and its seed, **When** compiled twice, **Then** both MIDI files are identical and match the pinned
   fingerprint.

---

### User Story 2 - Short exercises (Priority: P1)

A learner (human or model) gets short focused exercises, each demonstrating one technique (scale theme, chord loop, cadences,
modulation, tuplets, meter change, pickup, phrase on a track, density, Euclidean drums, walking bass, counterpoint).

**Independent Test**: Every exercise validates cleanly, is at most 8 bars, compiles, reproduces, and is canonical.

---

### User Story 3 - Provenance and originality guard (Priority: P1)

Reviewers can see, for every corpus plan, that it is original material written for MidiGenesis: a manifest records family,
purpose, provenance and pins; automated checks reject plans that carry lyrics, copied titles of a deny list, artist references,
URLs or duplicated melodic material across the corpus.

**Independent Test**: Manifest completeness; every file listed and every listed file present; originality checks pass.

### Edge Cases

- Line-ending differences in checked-out fixtures (pins computed from canonical content, not file bytes).
- A change in a generator that alters output must fail the reproduction pins (intended regression signal) — the pins are then
  re-recorded deliberately with a documented reason.
- Plans must stay canonical (formatter output) so the corpus doubles as formatter regression data.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The corpus MUST contain at least 8 five-minute song plans covering at least 8 distinct genre families and at
  least 12 short exercises.
- **FR-002**: Every plan MUST validate with zero errors and zero warnings, be in canonical form, compile, and reproduce
  byte-identical MIDI for its pinned seed; songs MUST last 285..315 seconds, exercises at most 8 bars.
- **FR-003**: A manifest MUST list every plan with id, kind, genre family, purpose, seed, pinned MIDI fingerprint and
  provenance; the test MUST fail for unlisted files, missing files or mismatched pins.
- **FR-004**: Plans MUST be original: no lyrics or free text beyond the title, no URLs, no artist/song references; titles and
  theme material unique within the corpus and not equal to any title in a documented deny list of well-known works.
- **FR-005**: Corpus checks MUST run without GUI and network, and existing fixtures and gates MUST remain unchanged.

### Key Entities

- **Corpus entry**: file, kind (song | exercise), family, purpose, seed, MIDI SHA-256, provenance.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of corpus plans validate cleanly, compile and reproduce their pinned fingerprint.
- **SC-002**: ≥ 8 genre families, ≥ 8 songs of 285..315 s, ≥ 12 exercises of ≤ 8 bars.
- **SC-003**: 0 originality-check violations.
- **SC-004**: All historical tests remain green in Debug, Release and core-only builds.

## Non-goals

- No audio rendering, listening evaluation or quality claims about the music; no imitation of artists or works.

## Assumptions

- Uses the MG-164 compiler (phrases on tracks, DENSITY). Original plans written for this feature; no external sources used.
