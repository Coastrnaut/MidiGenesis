# Feature Specification: Kick detection from the declared kit (new metric versions)

**Feature Branch**: `feat/g-sound-routing`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-1687 (CAP-0243 part 5, AC-7): "Yes, as a new version: kicks come from the track's declared drum map or kick
role, with GM 35/36 as the fallback. groove.kick_bass_alignment and the rhythm-relationship check bump their versions and
cards; frozen records keep version 1 values. The pitch-24 kit fixture tests the new version." Lead rule: the CHART reads
groove.kick_bass_alignment, so the new version goes under a new `_v2` id (owner decision 325); lock-r2 and Music's folders
are never touched.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: How is a drum track recognised as "the kick" by its name or group? → A: when one of the lower-case words (letters and digits) of its name or group is "kick" or "kicks" ("01 Kick", "Kick In", group "kick"); "kickdrum" as one word does not count.
- Q: Does the version 2 relationship check use the declared keys only on the kick track it is given? → A: yes; it is given one kick track, as version 1 is, and finds that track's kicks with the v2 rule (every note when the track is kick-named, else the declared keys, else 35/36).
- Q: Does the v2 metric get genre advisory ranges like v1? → A: no; it is a catalogue descriptor with the v1 target range 0.4..0.9 and no genre ranges, so nothing that scores genres reads it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A kit whose kick is not on key 36 is still measured (Priority: P1)

A musician writes drums for a sample library whose kick sits on key 24 (the `lanes set --map 36=24` case in the
professional guide). Today the kick-bass alignment says "no kick onset" because only General MIDI keys 35 and 36 count as
kicks. With the new version the musician declares where the kick is, and the measure reads the real kick.

**Why this priority**: it is the whole acceptance criterion; without it the measure is blind to remapped kits.

**Independent Test**: the pitch-24 kit fixture (drums with the kick on key 24 and a bass part locked to it) is measured;
the v2 measure is known and equals the value of the same song with the kick on key 36, while the v1 measure is unknown
exactly as before.

**Acceptance Scenarios**:

1. **Given** a song whose drum track plays its kick on key 24 and declares key 24 as its kick, **When** the metrics are
   computed, **Then** `groove.kick_bass_alignment_v2` is known and equals the v2 (and v1) value of the same song with the
   kick on key 36, and `groove.kick_bass_alignment` (v1) is unknown with its old explanation.
2. **Given** a drum track whose name or group names it as the kick (for example a split kit lane "01 Kick"), **When** the
   metrics are computed, **Then** every note of that track counts as a kick in v2, whatever its key.
3. **Given** a song that declares nothing, **When** the metrics are computed, **Then** v2 uses GM keys 35 and 36 on drum
   tracks and equals v1 exactly (value, confidence, unknown flag).

---

### User Story 2 - The kick/bass relationship check follows the same kick (Priority: P2)

The rhythm-relationship check (shared, complementary and displaced bass onsets against kick accents) finds the kick with
the same rule in its new version, so a key-24 kit gives the same findings as the key-36 kit.

**Independent Test**: on the pitch-24 fixture with one bass note moved off a kick accent, the version 2 check reports the
same counts and the same `rhythm.accent_displaced` finding as the key-36 song; the version 1 check still counts 0 kicks.

**Acceptance Scenarios**:

1. **Given** the pitch-24 fixture with one displaced bass note, **When** the version 2 check runs on the drum and bass
   tracks, **Then** its kick count, shared, complementary counts and findings equal those of the key-36 song.
2. **Given** any song, **When** the version 1 check runs, **Then** its result is unchanged (kicks only on keys 35/36).

---

### User Story 3 - Frozen records keep their values (Priority: P1)

Every recorded value, golden report, CHART score and lock statistic that reads `groove.kick_bass_alignment` stays the
same, because v1 is not changed; the v2 id is a new catalogue descriptor with its own card.

**Independent Test**: the v1 metric's formula, version and values are byte-identical (existing goldens unchanged except
the catalogue lists that enumerate every metric, which gain the v2 row); the CHART does not read the v2 id.

**Acceptance Scenarios**:

1. **Given** the existing metric goldens and CHART fixtures, **When** they are recomputed, **Then** every v1 value is
   unchanged and only reports that list every metric gain the new row.

### Edge Cases

- A declared kick key outside 0..127 or not a number: the declaration is ignored (counted as not declared) and the
  explanation says so; GM 35/36 is used.
- A declared kick key on a track that is not a drum track: only drum tracks (role drums/percussion or channel 10) are
  searched, as in v1.
- Both a kick-named track and a declared key: notes of the kick-named track count, plus notes on the declared keys on
  other drum tracks.
- A kick-named track that is not a drum track (for example a bass track named "kick bass"): it is not a kick track; only
  drum tracks qualify.
- Declared keys replace the GM fallback (the kick on 24 and the snare-like key 36 of a remapped kit are not mixed up).
- No kick at all under the v2 rule: v2 is unknown with an explanation that names the rule used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new metric `groove.kick_bass_alignment_v2` (version 2, groove family rules, same formula as v1 apart
  from the kick set) MUST be added beside the unchanged `groove.kick_bass_alignment`.
- **FR-002**: The v2 kick set MUST be, on drum tracks only (role drums or percussion, or channel 10): (a) every note of a
  drum track whose name or group has the word "kick" or "kicks" (lower-case words of letters and digits); (b) on the other drum tracks, notes on the declared kick keys
  when the song declares them; (c) otherwise notes on GM keys 35 and 36.
- **FR-003**: The kick keys MUST be declared in the song metadata `analysis.kick_keys` as a comma-separated list of
  whole numbers 0..127 (for example `24` or `24,25`); an invalid list is treated as not declared and the explanation
  names it.
- **FR-004**: With no declaration and no kick-named drum track, v2 MUST equal v1 exactly (value, normalized value,
  confidence, unknown flag).
- **FR-005**: The v2 explanation MUST name which rule found the kicks (kick-named tracks, declared keys, or GM 35/36).
- **FR-006**: The rhythm-relationship check MUST get a version 2 that finds kicks of the kick track with the same rule;
  version 1 keeps keys 35/36 only and its results do not change.
- **FR-007**: The v2 metric MUST have its own card (catalogue entry, registry documentation, relations row) and MUST NOT
  be read by the CHART, its lock statistics or composite weight profiles; nothing under lock-r2 or Music's folders
  changes.
- **FR-008**: Existing v1 values, fixture hashes and reports MUST stay byte-identical except catalogue listings that
  enumerate every metric, which gain the v2 row (each changed golden named in the evidence).

### Key Entities

- **Kick rule**: the order in which kicks are found (kick-named drum track, declared kick keys, GM 35/36).
- **Kick declaration**: the song metadata `analysis.kick_keys`.
- **Pitch-24 kit fixture**: a short song with drums whose kick is on key 24 (declared), a bass part locked to it, and
  its key-36 twin.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the pitch-24 fixture, v2 equals the key-36 twin's value to the last digit and v1 stays unknown.
- **SC-002**: On every song without a declaration or kick-named track in the existing metric fixtures, v2 equals v1
  (0 differences).
- **SC-003**: The version 2 relationship check gives identical counts and findings on the pitch-24 fixture and its key-36
  twin; version 1 results are unchanged on every existing test.
- **SC-004**: 0 changes to v1 values in existing goldens; the CHART and lock files are untouched.

## Assumptions

- "Declared drum map" is taken as a song-level declaration of the kick keys (`analysis.kick_keys`), in the same way the
  versioned family already reads `analysis.grouping`; "kick role" is taken as a drum track named or grouped as the kick,
  since the track roles have no kick role. Both are reversible lead decisions recorded here.
- The studio window shows metric values through the existing analysis views; no new window is needed.
- Research ruling g019 (old ids unchanged, the CHART reads the old ids) applies to this `_v2` id as to the MG-2063 ones.
