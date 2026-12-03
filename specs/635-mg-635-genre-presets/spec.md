# Feature Specification: MG-635 Genre presets

**Feature Branch**: `feat/mg-635-genre-presets` (spec directory `635-mg-635-genre-presets`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-635 Genre presets: Add pop, rock, lofi/hip-hop, R&B and trap presets with cited conventions and calibrated bands, without copied songs (research EP-14). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Each preset compiles a gate-passing fixture; conventions cite sources; no artist imitation. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead's engineering plan (docs/lab/engineering-plan.md, EP-14) found that the catalogue's 52 genre
profiles include none of the five genres people ask for most in the AI song flow: pop, rock, lofi/hip-hop, R&B and
trap. The song-craft register (docs/round5/research/song-craft-register.md, MG-635 row) records rock corpus sources
(S1120, S1121) and states that no primary source had been verified yet for lofi, R&B or trap conventions, so this
feature must find, verify and register its own.

A genre profile is a documented starting point: tempo band and default, metre, groove and its amount, harmonic
grammar, default key, bars per chord, form, the roles with their engines and instruments, humanization, written style
targets, rhythmic feel, harmonic tendency and the research sources it relies on. This feature adds five such profiles
after the existing 52, plus, for each, a weight profile for the composite score and a set of calibrated metric bands,
and one original MGL plan per preset that compiles and passes the hard gate.

**Predecessor divergence**: MG-634 (prompt aliases) is the plan's predecessor and is not recorded yet. This feature
does not depend on it: aliases that map prompt words to these ids are MG-634's scope; this feature only adds the ids.

## Clarifications

### Session 2026-12-03

Answered autonomously with documented, reversible defaults (Round 5 rule); no owner blocker.

- Q: Which seeds calibrate the metric bands, and how wide are they? → A: Seeds 1..8 with the preset's default
  request; each band is the observed min..max widened by 0.05 and clamped to 0..1, rounded to two decimals; where a
  cited source states a value (tempo, swing) the band basis names the source.
- Q: Where do the calibrated bands live and who reads them? → A: In the Qt-free genre profile record (appended field,
  empty for the 52 existing profiles); read by the core check and by any caller that interprets a preset's songs;
  no existing interpretation path changes.
- Q: What happens when a fixture fails lint or the gate? → A: The core check fails naming the fixture and every gate
  reason or lint error; nothing at runtime depends on fixtures.
- Q: Is the "lofi/hip-hop" preset one id or two? → A: One id `lofi_hiphop` (lo-fi hip-hop beats); a general hip-hop
  boom-bap preset is out of scope.
- Q: Does a fixture need to reproduce the preset's whole form? → A: No: a fixture is an original song plan that uses
  the preset's tempo band, metre, default key and engines with its own sections; form fidelity is proven by the
  compose path (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compose a song in one of the five genres (Priority: P1)

A person (or the in-app AI, or an MCP client) asks for a pop, rock, lofi hip-hop, R&B or trap song. The genre picker,
`midigenesis generate --preset ID` and every surface that lists presets offer the five new ids; composing with one
yields a complete multi-track song that follows the profile's documented conventions and passes the hard gate.

**Why this priority**: This is the gap EP-14 reports; without it the most requested genres fall back to unrelated
profiles.

**Independent Test**: For each of the five ids, compose with two seeds; the song has the profile's tempo, metre and
roles, every track has notes, it is deterministic per seed, different across seeds, and passes the hard gate.

**Acceptance Scenarios**:

1. **Given** the preset list, **When** a person lists presets, **Then** pop, rock, lofi_hiphop, rnb and trap appear
   after the 52 existing ones and the count reads 57.
2. **Given** preset `trap`, **When** a song is composed with seed 1, **Then** it uses the profile's tempo default and
   metre, contains one track per profile role, and the hard gate passes.
3. **Given** the same request twice, **When** composed, **Then** the MIDI bytes are identical; a different seed gives
   different bytes.

### User Story 2 - Start from a gate-passing MGL plan per genre (Priority: P1)

An AI or a person writing MGL wants a known-good starting plan for each genre. The repository holds one original
MGL fixture per new preset that uses the preset's tempo band, metre, default key and engines; the plan lints with no
errors and compiles to a song that passes the hard gate.

**Why this priority**: The acceptance criterion of the feature; it proves the presets are usable from the MGL path
the AI flow and MCP use.

**Independent Test**: Parse, lint and compile each fixture; hard-gate the result with the plan's declared registers.

**Acceptance Scenarios**:

1. **Given** `tests/fixtures/mgl/genres/<id>.mgl`, **When** it is linted, **Then** no error-severity finding is
   reported.
2. **Given** the same fixture, **When** compiled, **Then** the hard gate passes, the tempo lies inside the preset's
   tempo band, the metre and key equal the preset's, and every engine named in the plan is one of the preset's
   engines.
3. **Given** the fixtures, **When** checked for rights-safe text, **Then** none names an artist, song or recording or
   asks for imitation.

### User Story 3 - Trust where each convention comes from (Priority: P2)

A reviewer reads a preset's conventions (tempo band, swing, backbeat placement, harmony, form) and can follow each
to a registered, verified source with an exact locator, or sees it labelled as a general practice convention.

**Why this priority**: The acceptance requires that conventions cite sources; it also guards against invented
metadata.

**Independent Test**: Every new profile's sources field names at least one register id; every named id exists in
docs/research/sources.json; the research check passes; the Round 5 research note lists each convention with its
source and locator.

**Acceptance Scenarios**:

1. **Given** profile `lofi_hiphop`, **When** its sources are read, **Then** each listed id exists in the register and
   the note maps its tempo band and swing amount to the sources' located claims.
2. **Given** the register, **When** `python -I scripts/research_check.py` runs, **Then** it reports OK.

### User Story 4 - Score and interpret songs in these genres (Priority: P2)

Evolution, export quality reports and the studio's score panel look up a weight profile by preset id; the five new
ids resolve to a weight profile, and each preset's calibrated metric bands say which metric values its own generated
material falls in.

**Independent Test**: looking up the weight profile by preset id succeeds for the five ids with weights over catalogued metrics summing
to 1; composing with seeds 1..4 yields metric values inside every band of the preset.

**Acceptance Scenarios**:

1. **Given** id `rnb`, **When** a weight profile is requested, **Then** one is returned whose weights sum to 1 and
   name only catalogued metrics.
2. **Given** a preset's bands, **When** its songs for the calibration seeds are measured, **Then** each metric value
   lies inside its band.

### Edge Cases

- An unknown preset id still fails with `song.unknown_preset` (unchanged).
- A tempo request outside the preset band is allowed with the existing note (unchanged behaviour).
- A band names a metric that is unknown for a song (insufficient material): the check reports it rather than
  treating it as zero; bands only use metrics that are known for the preset's songs.
- A fixture that fails lint or the gate fails the check naming the fixture and every reason.
- The distinctness rule: each new profile differs from every other profile in at least 4 of the 12 descriptor
  fields.
- Existing profile order, parameters, fixtures and catalogue hashes stay unchanged; only appended entries and the
  regenerated counts change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue MUST offer five new profiles with ids `pop`, `rock`, `lofi_hiphop`, `rnb`, `trap`,
  appended after the existing 52 in that order; the 52 existing profiles and the 10 historical presets keep their
  order and parameters.
- **FR-002**: Each new profile MUST define tempo band and default, metre, groove and amount, harmonic grammar,
  default key, bars per chord, form, roles with registered engines and catalogued instruments, humanization, at
  least three style targets, rhythmic feel, harmonic tendency and sources.
- **FR-003**: Each new profile's sources MUST name at least one verified research register id; every convention the
  profile documents MUST be traceable in the Round 5 research note to a source locator or be labelled
  "general practice convention".
- **FR-004**: Each new profile MUST carry calibrated metric bands (metric id, low, high, basis); every band's metric
  MUST be in the metric catalogue; the preset's own songs for the calibration seeds (1..8) MUST fall inside every
  band; bands are the observed range widened by 0.05, clamped to 0..1.
- **FR-005**: Each new id MUST resolve to a weight profile (weights over catalogued metrics, normalized to 1); the 10
  existing weight profiles stay unchanged.
- **FR-006**: The repository MUST hold one original MGL fixture per new preset; each MUST lint without errors,
  compile, pass the hard gate with its declared registers, use a tempo inside the preset band, the preset's metre and
  default key, and only engines of the preset.
- **FR-007**: Composing each new preset for seeds 1 and 2 MUST produce a valid, deterministic, seed-sensitive song
  that passes the hard gate.
- **FR-008**: No new profile text or fixture MAY name an artist, song or recording or ask for imitation (the existing
  rights-safe word list applies, extended to the fixtures).
- **FR-009**: Each new profile MUST differ from every other profile in at least 4 of the 12 descriptor fields.
- **FR-010**: Documentation counts (presets 52 to 57), the genre profile guide and the catalogue integration report
  MUST be updated; nothing else in them may change.
- **FR-011**: New sources MUST use ids S1250..S1279 (this feature used S1250..S1258), each verified by a read-only
  fetch, and be added to the JSON register, the Markdown register and the Round 5 research note. Each new register
  entry MUST fill the register's required fields (bibliographic fields, access date, verification level and how it
  was verified, claim, exact section or locator, limitations, provenance and license, decision) and, for these
  sources, also the method, design hypothesis, alternatives and the test that checks the decision; the research check
  enforces the required fields.
- **FR-012**: Privacy is not applicable at runtime and is stated as such: the profiles, bands, weight profiles and
  fixtures are static program and test data that hold no personal data, prompts, credentials or key material, and
  composing or checking a preset makes no network connection. The only network use was the one-time read-only source
  verification fetches during research, which sent no personal or project data.

### Non-goals

- Prompt aliases that map words such as "hip hop" or "R and B" to the new ids (MG-634).
- New engines, instruments, groove templates or MGL syntax.
- Listening claims, authenticity claims or genre definitions: profiles are starting points.
- Changes to existing profiles, weight profiles, style targets or metric definitions.

### Key Entities

- **Genre profile**: an existing catalogue entry type; five appended.
- **Calibrated band**: metric id, low and high on the normalized value, and a basis text that names the calibration
  seeds and any source.
- **Weight profile**: existing type (weights and point targets per metric); five appended.
- **Genre fixture**: an original MGL plan per new preset.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 new presets compile their fixture to a song that passes the hard gate, with 0 lint errors.
- **SC-002**: 5 of 5 new presets compose gate-passing songs for seeds 1 and 2.
- **SC-003**: 100% of new profiles name at least one register id, and 100% of named ids exist in the register.
- **SC-004**: 0 forbidden rights terms in the new profiles and fixtures.
- **SC-005**: The preset count reads 57 everywhere it is documented; the 52 existing profiles are byte-for-byte
  unchanged in parameters (checked by the existing profile tests).
- **SC-006**: Every calibrated band contains the preset's values for all calibration seeds.

## Assumptions

- "Calibrated" means fitted to the preset's own deterministically generated songs for fixed seeds (synthetic
  material, no corpus, no listening), with cited conventions where a source states a value; it is not a quality
  judgement.
- The five profiles use family `popular`, which already exists.
- Swing amounts map to the existing groove templates (for example a 16th swing ratio near 1.2:1 is the `swing_16th`
  template at amount 0.25).
- Fixture songs are original material written for this feature.
