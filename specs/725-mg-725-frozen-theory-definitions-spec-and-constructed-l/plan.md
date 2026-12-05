# Implementation Plan: Frozen theory definitions spec and constructed labelled fixtures

**Branch**: `feat/mg-725-theory-definitions` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/725-mg-725-frozen-theory-definitions-spec-and-constructed-l/spec.md`

## Summary

First a written definitions spec, `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, states the nine
rules (parallel fifths; parallel octaves and unisons; hidden fifths and octaves in the outer voices; voice crossing;
spacing wider than an octave between adjacent upper voices; range against the instrument profile; unresolved leading
tone; unresolved chordal seventh; cadence type at phrase ends: PAC, IAC, HC, PC, DC) and the key-finding procedure from
cited sources only (Huron 2001 for the voice-leading rules; Krumhansl and Kessler 1982, Temperley 1999 and Albrecht and
Shanahan 2013 for key profiles; the open textbooks for tendency tones and cadences, which Huron does not cover), with
hand-worked examples per rule and the shared located-finding JSON schema. It is frozen with its sha256 in
`tests/r6/theory/fixtures/manifest.json` (committed before any fixture or generator code), and later features may not
change it (`governance.r6_theory_definitions_frozen`).

Then a seeded generator (`scripts/experiments/validity.py`, Python standard library, `python -I`) builds small
constructed passages in three textures (two-voice, four-voice chorale, pop melody + three chord voices + bass) with
planted, labelled positives and hard negatives of every rule, key passages in all 24 keys in six classes at 2, 4 and 8
bars (4,320), and contradiction cases whose chord map is in another key. Labels come from construction only and are
written as JSON beside each SMF, plain JSON note list and MGL file. Every rule passage is verified by an exhaustive
implementation of the frozen definitions to contain exactly its planted instances (rejected draws counted). Development
and test splits are fixed by seed; a sha256 manifest pins everything. `governance.r6_theory_fixtures_manifest`
regenerates both splits and checks hashes, counts, labels against construction parameters and hard-negative coverage
(planted-defect self-test first); `core.r6_theory_fixtures_load` loads the committed development split through the core
SMF reader, MGL compiler and JSON reader.

## Technical Context

**Language/Version**: Python 3.10+ standard library (generator and governance checks, `python -I`); C++20 for the one
core test program (tests only, no `src/` change); CMake test registration.

**Primary Dependencies**: `scripts/experiments/stats.py` `RandomStream` (xoshiro256**, the core generator, version-stable
seeding); core `mg::midi::readSmf`/`smfToComposition`, `mg::mgl::parseText`/`compile`, `mg::Json` in the C++ test.

**Storage**: files under `tests/r6/theory/fixtures/` (manifest and committed development split); the test split and the
key set are regenerated on demand (byte-identical, hashed in the manifest).

**Testing**: CTest `governance.r6_theory_definitions_frozen`, `governance.r6_theory_fixtures_manifest` (Python, label
governance) and `core.r6_theory_fixtures_load` (mg_core_tests program, label core, runs in every preset).

**Target Platform**: Windows x64, MSVC presets (windows-msvc-release; core-release by the gate and CI).

**Project Type**: test fixtures, experiment-pipeline script and contracts.

**Performance Goals**: full regeneration (development + test + key set + contradictions, about 9,700 passages, hashed in
memory) under 5 minutes on a slot machine with at most 4 worker processes; test TIMEOUT 900.

**Constraints**: offline, 0 USD, no provider; no `src/` change (Qt-free core untouched); Python only in
`scripts/experiments/` (`mg_repo_check no-python-tooling`); deterministic bytes (fixed PRNG, sorted JSON, LF).

**Scale/Scope**: 9 rules x (240 positives + 240 hard negatives, cases round-robin) in the test split (minimum 200 each); 4,320 key passages; 576
contradiction cases; development split of 216 rule passages, 144 key passages, 24 contradiction cases and the worked
examples of the definitions spec.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: CTest on the existing presets; no new toolchain; one core test program. |
| II Offline, deterministic core | Pass: no `src/` change; generation is offline and deterministic (seed family 20261203, version-stable PRNG). |
| III Modular engines, safe integrations | Pass: no provider, no network, no engine change. |
| IV Verified MIDI correctness | Pass: every SMF is read back by the core reader in `core.r6_theory_fixtures_load` and compared with the note list. |
| V Test-first, evidence | Pass: the three named tests and the planted-defect self-tests are written before the fixtures; evidence under `.autonomy/evidence/MG-725/`. |
| VI Honest quality, no unsupported claims | Pass: unverified profile values (Albrecht-Shanahan) and the "temperley" naming are stated as gaps; no SATB range values claimed; conventions marked. |
| VII Provenance, privacy, licence | Pass: every passage is constructed from parameters (no copied music); sources cited with access status; quotes under 15 words; MIT licence untouched. |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/725-mg-725-frozen-theory-definitions-spec-and-constructed-l/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/README.md      (points to the two round6 contracts)
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
docs/lab/engineering/rounds/round6/contracts/
├── theory-definitions.md    (frozen; sha256 in the manifest; LF via .gitattributes)
└── theory-fixtures.md       (fixture formats, label and manifest schema, splits, counts, commands)
scripts/experiments/
├── validity.py              (new: `theory` subcommands: generate, check, check-definitions, self-test, write-manifest)
└── README.md                (one row added)
tests/r6/theory/fixtures/
├── manifest.json
└── dev/<passage_id>.{mid,notes.json,mgl,label.json}
tests/r6/theory/theory_fixtures_load_check.cpp   (core.r6_theory_fixtures_load)
tests/governance/CMakeLists.txt                  (two governance tests)
tests/core/CMakeLists.txt                        (one core test)
.gitattributes                                   (LF / binary rules for the frozen spec and the fixtures)
```

**Structure Decision**: the generator and both governance checks live in one Python file in `scripts/experiments/`
(the only allowed Python place; owner rule: few, readable files). The core test is C++ because it must read the
fixtures exactly as the product does.

## Design

### Order of work (freeze before fixtures)

1. Write `theory-definitions.md`; record its sha256 in a manifest stub; commit (the freeze commit). Only then write
   the generator.
2. Write the tests and their self-tests (planted defects) against the contract; they fail while no fixture exists.
3. Write the generator; generate; write the full manifest; commit the development split.

### Generator (scripts/experiments/validity.py)

- Grid: 4/4, PPQ 480, quarter-note grid; a passage is a per-quarter state of every voice (pitch, onset or held, or
  rest), converted to notes. Voices in fixed role order: two_voice U, L; chorale S, A, T, B; pop M, C1, C2, C3, Bs.
- Range profiles (conventions): `fixture.upper [60, 81]` (U, S, M), `fixture.middle [53, 74]` (A),
  `fixture.low_middle [48, 69]` (T), `fixture.lower [36, 64]` (L, B, Bs), `fixture.compass [41, 79]` (C1..C3, after
  Huron's registral compass).
- Harmony (chorale, pop): half-note chord slots from generic progression templates (I-IV-V-I family, minor with the
  harmonic-minor V), last bar optionally one whole-note chord (cadence passages). Two-voice passages have no chord map
  and draw pitches from the key's scale.
- Search: randomized depth-first search over the grid with a fast local step check (pair motion classes, inversion,
  spacing, range, leading-tone and seventh resolution at chord changes). A plant fixes or filters the states around
  its location (bar 2 or 3, beat 1 or 3) and is the only place allowed to break a rule. The finished passage is then
  checked by the exhaustive detector (the frozen definitions applied to the note list, independent of the grid); a
  mismatch between detected findings and the planted label set rejects the draw and the stream advances
  (`rejected_draws`, `search_restarts` recorded).
- Cases: per rule positive and hard-negative cases (contracts/theory-fixtures.md); the seven named near misses plus
  named extra near misses (`hn.oblique_fifth`, `hn.unequal_fifths`, `hn.contrary_octaves`, `hn.octaves_across_rest`,
  `hn.hidden_upper_step`, `hn.hidden_lower_step`, `hn.hidden_inner`, `hn.adjacent_unison`, `hn.voice_overlap`,
  `hn.spacing_bass_pair`, `hn.range_on_bound`, `hn.lt_held_dominant`, `hn.lt_non_dominant`, `hn.seventh_held_chord_tone`,
  `hn.seventh_resolved`, `hn.cadence_v7_end`, `hn.cadence_v_inverted_end`, `hn.cadence_v_departure`,
  `hn.cadence_midphrase`).
- Key passages: built directly per class (no search), with construction checks (pitch collection, class conditions,
  exact equal durations where the class requires them).
- Contradictions: K1 notes; chord map of the same harmonic rhythm in X+2, the relative minor, the parallel minor, or
  the dominant key; MGL KEY is the chord-map key (declared side), the notes stay in X.
- Seeds: passage seed = 20261203 x 10^6 + split offset (development 0, test 500,000) + index; the per-passage
  `RandomStream(seed)` drives every choice; redraws continue the same stream.
- Output per passage: `<id>.mid` (type 1, conductor track with tempo 120 and 4/4, one named track per voice; no key
  signature so the key is never leaked), `<id>.notes.json`, `<id>.mgl` (where expressible), `<id>.label.json`.
- Determinism: JSON with sorted keys and fixed separators, LF, integer ticks; fixed PRNG; no wall clock.

### Checks

- `theory check-definitions`: sha256 of the definitions file equals `manifest.definitions.sha256`; every rule section
  (`vl.*`, `cad.type`, `key.estimate`) has a `Sources` line with a locator and a `Worked example`; the key worked-example
  numbers recompute.
- `theory check`: regenerates development and test splits, key set and contradictions in memory; compares every
  committed development file with its manifest hash and the regenerated bytes; compares group and set hashes of the
  test split; counts positives and hard negatives per rule (>= 200 each in test; every named near miss present in both
  splits); re-derives every label's expected findings from its construction parameters; re-runs the exhaustive
  detector; checks key-label construction conditions.
- `--self-test` plants: a definitions byte change, a label moved off its construction location, a rule with its hard
  negatives removed, a changed fixture byte, an unlisted file, a key label in a wrong key, a passage with an unplanted
  instance; each must be reported.

### Exit codes and evidence

No studio CLI command, exit code or diagnostic code is added. `validity.py theory check*` exits 0 with its OK line or 1
with one `FAIL <what>: <passage, file or rule>` line per finding (2 on unreadable input). Evidence: the named-test and
full-suite logs under `.autonomy/evidence/MG-725/` with command, exit code, log sha256 and revision. No credential, user
home path or personal data in fixtures, labels, manifest or evidence.

### Core test (tests/r6/theory/theory_fixtures_load_check.cpp)

For every committed development passage: SMF via `readSmf` + `smfToComposition`, MGL via `parseText` + `compile`, the
note list via `Json::parse`; the three note sets are equal per voice (onset, duration, pitch), the MGL chord map equals
the note list's chords, and every expected finding of the label names existing voices sounding at its tick.

## Assumptions

- A1 Research input RP-183 is the literature basis; the frozen spec cites the primary sources directly with the access
  status RP-183 recorded (Huron 2001 read in full; KK 1982, Temperley 1999, AS 2013 metadata and abstract only).
- A2 Lead decisions D1-D7 (spec Assumptions) are applied in the frozen spec; labels whose truth depends on another
  reading carry `reading_dependent`.
- A3 The test split and the key set are not committed (about 39,000 small files would slow every slot and gate
  checkout); they are regenerated byte-identically and pinned by group and set hashes in the manifest
  (reversible lead decision D8). The development split is committed.
- A4 Labels never depend on profile values, so the Albrecht-Shanahan gap does not block this feature; MG-736 verifies.
- A5 Python 3.10+ is available to CTest as for the other governance checks; the core test needs no Python.
- A6 Key passages and contradiction cases are not checked for voice-leading findings (their labels are keys only).
- A7 Two-voice passages carry no chord map, so the leading-tone, seventh and cadence rules are not applicable to them
  (stated per label in `rules_not_applicable`).

## Known issues

- Temperley 1999's own matching formula and Albrecht-Shanahan's printed table were not read (closed access); the frozen
  spec states them as gaps for MG-736.
- MGL cannot express some key-control durations (pentatonic equal durations of 2/5 of a bar); those passages have no
  MGL file and the label says why.

Analyze (2026-12-05): 0 CRITICAL, 0 HIGH; fixed: US4 chord-map wording (note list, not label), FR-014 scan task
added to T022. Remaining LOW: the prompt's core-release build step is left to the gate and CI (owner rule B6).

## Complexity Tracking

No constitution violations.
