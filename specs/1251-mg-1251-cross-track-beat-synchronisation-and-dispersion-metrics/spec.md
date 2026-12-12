# Feature Specification: Cross-track beat synchronisation and dispersion metrics

**Feature Branch**: `feat/mg-1248-1252-metrics` (group of MG-1248..MG-1252; spec folder
`specs/1251-mg-1251-cross-track-beat-synchronisation-and-dispersion-metrics`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1251 (backlog group PG-27, source keys G-04 and CX015-0218; nearest MG-264). Scope: evaluate_metrics
reports symbolic cross-track beat synchronisation and dispersion (CBS/CBD). Acceptance: AC-1 metrics_catalog lists
the metric with its definition and the literature source [pass: catalog golden / fail: metric missing]; AC-2
evaluate_metrics gives the expected value on a planted fixture [pass: two tracks on the same beats -> CBS 1 / fail:
kick-bass alignment reused]. Literature: "SyncTrack: Rhythmic Stability and Synchronization in Multi-Track Music
Generation", 2026, arXiv:2603.01101, Sec 4 (CBS and CBD definitions) and Table 5 (recorded in
`docs/lab/engineering/rounds/round6/style-bands-sources.json`; real Slakh2100 tracks reach CBS 0.57).

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions), recorded as a lead-reviewable decision.

- Q: Do drum tracks take part in cross-track synchronisation? → A: Yes; the published measure covers every track of the mix; FR-002.
- Q: How close to the beat must an onset be to count as a beat onset? → A: Within one eighth of a beat on either side (60 ticks at 480 per beat); FR-002.
- Q: How are pairs combined into one CBS value? → A: Unweighted mean of per-pair Jaccard ratios over all unordered pairs of taking-part tracks; FR-003.
- Q: In what unit is CBD reported? → A: Fractions of a beat (tempo-independent), normalized by dividing by 0.125 beats and clamping; FR-004.
- Q: Are both metrics descriptors? → A: Yes; neither is a quality score; FR-001.

## User Scenarios & Testing *(mandatory)*

The users are a person or agent reading the metric vector through `evaluate.metrics`, and a researcher comparing
multi-track synchronisation with the published CBS/CBD.

### User Story 1 - See how well the tracks agree on the beat (Priority: P1)

A person wants to know whether all tracks of the song articulate the same beats (synchronisation) and how far apart
in time their beat onsets are when they do (dispersion), across every pair of tracks and not only kick and bass.

**Why this priority**: it is the feature (AC-2); the existing groove metrics look at the kick and bass pair only.

**Independent Test**: a planted song with two non-drum, non-bass tracks (piano and strings) playing on exactly the
same beats, and a variant where the second track is shifted by a small offset and drops half of its beats.

**Acceptance Scenarios**:

1. **Given** two tracks with onsets on exactly the same beats, **When** `evaluate.metrics` measures the song,
   **Then** `rhythm.cross_track_beat_sync` is known with value 1 and `rhythm.cross_track_beat_dispersion` is known
   with value 0 (AC-2 pass).
2. **Given** the same song, **When** `groove.kick_bass_alignment` is read, **Then** it is unknown (there is no kick or
   bass track) while CBS is known (AC-2 planted failure: an implementation that reused kick-bass alignment would
   report unknown and fail scenario 1).
3. **Given** a variant where the second track plays only every other beat, **When** it is measured, **Then** CBS is
   0.5 (half of the beats in the union are shared).
4. **Given** a variant where the second track is shifted 30 ticks late at 480 ticks per beat on every beat, **When** it
   is measured, **Then** CBS stays 1 (within the beat tolerance) and CBD is 15/480 = 0.03125 beats.
5. **Given** a song with fewer than two tracks that have at least four beat onsets, **When** it is measured, **Then**
   both metrics are unknown with the reason.

---

### User Story 2 - Find the metrics and their source in the catalog (Priority: P1)

**Why this priority**: AC-1.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the catalog golden is generated, **Then** it lists both ids with formula and a
   source naming SyncTrack 2026 (arXiv:2603.01101 Sec 4) (AC-1 pass); the golden check fails when one is missing.
2. **Given** `metrics.catalog`, **When** it lists every metric, **Then** each id appears once.

### Edge Cases

- Beat onsets come from note onsets near a beat position (tolerance one eighth of a beat each side), replacing the
  published per-track audio beat tracking; drum tracks take part (cross-track means every track).
- A track with several onsets near one beat uses the closest one.
- Tracks with fewer than four beat onsets are left out.
- Beats are counted on the first meter's beat length from tick 0.
- CBD averages over beats shared by at least two tracks; when no beat is shared, CBD is unknown and CBS is 0.
- Tempo changes do not change the values (ticks, not seconds).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The registry MUST include `rhythm.cross_track_beat_sync` (CBS) and `rhythm.cross_track_beat_dispersion`
  (CBD) in family `literature`, category Rhythm, kind descriptor, version 1.
- **FR-002**: For every track (drums included) and every beat index b (beat tick = b x beat length), the track has a
  beat onset at b when one of its notes with positive duration starts within one eighth of a beat of the beat tick;
  its offset is that onset minus the beat tick (closest onset; ties: earlier).
- **FR-003**: Tracks with at least four beat onsets take part. CBS = mean over all unordered pairs of taking-part
  tracks of |shared beat indices| / |union of beat indices| (Jaccard).
- **FR-004**: CBD = mean over beat indices present in at least two taking-part tracks of the population standard
  deviation of those tracks' offsets, divided by the beat length (unit: beats); normalized = min(1, CBD / 0.125).
- **FR-005**: confidence = min(1, union beat count over all tracks / 64).
- **FR-006**: Both unknown, with reason, when fewer than two tracks take part; CBD also unknown when no beat index is
  shared.
- **FR-007**: The explanations MUST state the track count, pair count and shared beat count.
- **FR-008**: Registry entries MUST carry formula, units, direction, advisory range (CBS 0.3-0.8, CBD 0.0-0.4),
  scope, confidence, unknown conditions, overlap (`shared-input: groove.kick_bass_alignment,
  groove.onset_collision_density`), fixture and a source naming SyncTrack 2026 arXiv:2603.01101 Sec 4 and stating
  the symbolic adaptation (onsets near the beat grid instead of audio beat tracking).
- **FR-009**: All metric surfaces pick the metrics up from the registry; validity cards and relation declarations
  exist; existing metric values unchanged; Qt-free core, offline.

### Key Entities

- **Beat onset**: (track, beat index, offset in ticks).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Two tracks on the same beats give CBS exactly 1 and CBD exactly 0 while kick-bass alignment is unknown.
- **SC-002**: The half-beats and 30-tick variants give CBS 0.5 and CBD 0.03125 beats.
- **SC-003**: The catalog golden lists both metrics with definition and publication; removal fails the check.
- **SC-004**: Existing metric values are unchanged on the reference fixtures.

## Assumptions

- Beat positions in symbolic data are known exactly, so the published beat tracking reduces to finding onsets near
  the beat grid; the tolerance of one eighth of a beat is a documented default.
- Shared group decisions as in MG-1248.
