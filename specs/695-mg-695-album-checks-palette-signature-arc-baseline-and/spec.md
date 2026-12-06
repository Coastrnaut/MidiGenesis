# Feature Specification: Album checks: palette, signature, arc baseline and order profiles

**Feature Branch**: `feat/mg-695-743-album-dedup-lab` (group branch; feature MG-695, research id R6-056)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-695 (R6-056) Album checks: palette, signature, arc baseline and order profiles. Why: theme
T13 (Album structure); informs paper reasons C18-R1, C18-R3, C18-R4 (moves no claim reason). Who: people and agents
using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: album constraints are checked, not only
declared (C18). Acceptance: palette violations flagged; arc report shows observed vs shuffle percentile; duplication
threshold reported. Failure that must be detectable: a declared album constraint is never checked."

## Context

An album (MG-629) declares a bible: motifs, a harmonic signature, an instrument palette, a tempo band and a key set,
plus an arc template for the track order. Today the tempo band and the key set are checked, but the palette and the
harmonic signature are only validated and stored: nothing ever compares them with the realised songs. The arc check
scores one hard-coded template and gives no baseline, so a reader cannot tell whether a "passing" order is better than
a random order of the same tracks. Two near-identical songs on one album are not detected at all. This feature checks
every declared album constraint on the realised tracks, makes the order profile an explicit, selectable choice, reports
the observed order against the distribution of all (or sampled) orders, and screens track pairs for near-duplication
with a stated threshold. All results are guards and descriptions, never quality judgements.

## Clarifications

### Session 2026-12-06

- Q: Default arc? → A: None preselected: the profile is an explicit parameter (`orderProfile` in the API,
  `--order-profile <name>` on the studio album commands), recorded in the album and the manifest; with no profile the
  arc check reports `no profile chosen` and runs no arc test. Experiments name the profile in their entry; tests use a
  scripted choice.
- Q: Duplication screen? → A: Queries the all-voices fingerprints of R6-019; no separate fingerprint code.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Palette and harmonic signature are checked on the realised tracks (Priority: P1)

A person or agent declares an album palette (parts with General MIDI programs) and a harmonic signature (a roman-numeral
progression). After songs are produced, the album check reports every realised instrument that is not in the palette
and, for each track, whether the signature progression is realised in its harmony.

**Why this priority**: it closes the gap named in the failure line (a declared constraint never checked).

**Independent Test**: `core.r6_album_palette`.

**Acceptance Scenarios**:

1. **Given** an album whose palette lists programs {0, 33, 48} and a produced track whose pitched parts use programs 0
   and 81, **When** the album checks run, **Then** a palette violation names the album track, the song part and
   program 81, and the program-0 part is not flagged.
2. **Given** a produced track whose parts all use palette programs, **When** the checks run, **Then** the palette
   outcome for that track is `pass` with zero violations; drum and percussion parts are never flagged.
3. **Given** an album with an empty palette, **When** the checks run, **Then** the palette outcome is
   `not_applicable` (nothing was declared), never `pass`.
4. **Given** a harmonic signature `I-V-vi-IV` and a produced track whose realised chord sequence contains I, V, vi, IV
   consecutively (extensions such as vi7 count as vi; repeated chords count once), **When** the checks run, **Then**
   the signature outcome for that track is `pass` with the bar where it starts; **Given** a track whose chords never
   form the sequence, **Then** the outcome is `fail` and names the track.
5. **Given** a track that has no song version yet, **When** the checks run, **Then** its palette and signature
   outcomes are `not_measured` (planned only), never `pass`.

---

### User Story 2 - The arc is judged against all other orders under an explicit order profile (Priority: P1)

An experiment runner chooses an order profile by name and asks how the album's track order scores under it compared
with every other order of the same tracks. The report shows the observed score, the number of orders compared, how
they were drawn (all orders up to 8 tracks, a seeded sample of 10,000 above), the distribution of scores and the
observed order's percentile. With no profile chosen, no arc test runs.

**Why this priority**: an arc "pass" means nothing without a baseline (acceptance line 2).

**Independent Test**: `core.r6_album_arc_shuffle`.

**Acceptance Scenarios**:

1. **Given** a 6-track album whose readings have one known best order under profile `classic-v1`, **When** the arc
   baseline runs for that order, **Then** it compares 720 orders, reports the observed score and a percentile of at
   least 99, and **When** it runs for the known worst order, **Then** the percentile is at most 1.
2. **Given** the same album, **When** the profile `rise-v1` (energy rises through the album) or `arch-v1` (energy rises
   to one interior peak and falls) is chosen, **Then** the report names that profile, its scoring rule and its own
   percentile, and a monotonically rising order is the best order under `rise-v1`.
3. **Given** no profile is chosen (neither passed nor stored in the album), **When** the arc baseline is requested,
   **Then** it reports `no profile chosen`, compares no orders and runs no arc test, and this is not an error.
4. **Given** an album of 10 tracks, **When** the baseline runs, **Then** it reports method `sampled`, 10,000 orders,
   the seed, and the same numbers on every run with that seed.
5. **Given** an unknown profile name, **When** it is chosen as the order profile, **Then** it is refused with
   `ws.album.order_profile` and no report (as an arc template it is refused with the existing `ws.album.field`).
6. **Given** a profile chosen and stored in the album, **When** the album is saved and read back, **Then** the stored
   profile is the one used, and the exported album manifest names it.

---

### User Story 3 - Near-duplicate tracks are screened with a stated threshold (Priority: P2)

A person producing an album wants to know whether two tracks are near copies of each other. The screen compares every
pair of produced tracks, reports each pair's resemblance and containment, flags pairs at or above the threshold and
states the threshold, its status (provisional, uncalibrated) and the representation it used.

**Why this priority**: acceptance line 3; protects the album from accidental self-repetition.

**Independent Test**: `core.r6_album_dup_screen`.

**Acceptance Scenarios**:

1. **Given** an album where track B is a transposed copy of track A and track C is unrelated, **When** the screen
   runs, **Then** pair (A, B) is flagged with resemblance at or above the threshold, (A, C) and (B, C) are not flagged,
   and the report states the threshold value, `provisional` status and the representation name and version.
2. **Given** a caller-chosen threshold, **When** the screen runs, **Then** the report states that value with status
   `caller_set`; a threshold outside (0, 1] is refused with `ws.album.dup_threshold`.
3. **Given** fewer than two produced tracks, **When** the screen runs, **Then** it reports zero pairs and outcome
   `not_applicable`.

### Edge Cases

- Tracks without a song version are skipped by the palette, signature and duplication checks and listed as
  `not_measured`.
- A harmonic signature of one chord is satisfied by any occurrence of that chord.
- An album with 0 or 1 tracks: the arc baseline compares 1 order (percentile 100 when a profile is chosen).
- Ties in the arc score count half (mid-rank percentile), so identical scores never inflate a percentile.
- Part programs are compared exactly (0..127); a song part's program comes from its track definition.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album checks MUST compare every pitched part of every produced track with the declared palette and
  report each part whose program is not in it (album track id, song part name, program). Empty palette:
  `not_applicable`. Drums and percussion are never checked.
- **FR-002**: The album checks MUST check the declared harmonic signature on each produced track's realised chord
  sequence (consecutive repeats merged, roman numerals compared without extension figures) and report `pass` with the
  starting bar or `fail` per track. Empty signature: `not_applicable`.
- **FR-003**: Order profiles MUST be selectable by name from a catalogue of at least three: `classic-v1` (the MG-629
  classic rules: score = number of order-dependent rule failures), `rise-v1` (score = number of steps where energy
  falls by more than the margin) and `arch-v1` (score = number of steps that break a single rise to the highest
  interior track and a fall after it, beyond the margin). Lower score is better. Each profile has a written rule.
- **FR-004**: The arc baseline MUST report, for a chosen profile: profile name and rule, observed score, number of
  orders compared, method (`exhaustive` up to 8 tracks, `sampled` with 10,000 seeded orders above), seed, the score
  distribution (score -> count) and the observed percentile = 100 x (orders scoring worse + half the orders scoring
  equal, the observed order included) / orders compared.
- **FR-005**: No profile is preselected: the profile is an explicit parameter (`orderProfile`) or the album's stored
  choice; with neither the arc baseline reports `no profile chosen` and runs no arc test. The `--order-profile <name>`
  option of the studio album commands passes this parameter; the studio arc command that exposes it is MG-702.
- **FR-006**: The album record MUST be able to store the chosen order profile; the stored choice survives save and
  reload and is named in the album export manifest. Albums without a stored profile keep their existing bytes.
- **FR-007**: The album's arc template MUST accept any catalogue profile name (not only `classic-v1`); an unknown
  arc template name stays refused with the existing `ws.album.field` (FR-010: the existing album check keeps its
  diagnostics), and an unknown `order_profile` or `orderProfile` is refused with `ws.album.order_profile`.
- **FR-008**: The duplication screen MUST compare every pair of produced tracks through the shared detector library
  only (the MG-743 representations built on the MG-687 all-voices fingerprint lines; no fingerprint or n-gram code of
  its own), report resemblance and both containments per
  pair, flag pairs at or above the threshold and state threshold value and status (`provisional`, default 0.5, or
  `caller_set`) and the representation name and version.
- **FR-009**: All checks are deterministic, offline and part of the Qt-free core: zero outbound connections, no
  provider, 0 USD.
- **FR-010**: Existing album results (MG-629 arc check, MG-630 metrics, the existing album commands) MUST stay
  unchanged for albums that do not use the new fields.
- **FR-012**: The tempo band and key set stay checked by the existing album arc check (rules `tempo_in_band` and
  `key_in_set`, unchanged); with FR-001 and FR-002 every declared bible constraint except the motifs (measured by the
  album metrics of MG-630) is checked on the realised tracks.
- **FR-013**: The album's `arc_template` selects the rules of the album arc check (and of sequencing); the stored
  `order_profile` is the choice used by the arc baseline when no `orderProfile` argument is given. The two may differ;
  neither is ever filled in by default.
- **FR-014**: Evidence is the ctest logs of the three named tests under `.autonomy/evidence/MG-695/` (command, exit
  code, log sha256, revision); fixtures are the frozen original R6-004 songs and hand-built readings; no credentials,
  provider data or personal paths appear in evidence.
- **FR-011**: Failures are diagnostics with codes `ws.album.order_profile` and `ws.album.dup_threshold`; this feature
  adds no CLI command and no exit code (the arc command is MG-702).

### Key Entities

- **Order profile**: name, scoring rule text, score function over an ordered list of track readings.
- **Arc baseline report**: profile (or `no profile chosen`), observed score, orders compared, method, seed,
  distribution, percentile.
- **Album check report**: palette findings, signature findings, per track `pass`/`fail`/`not_applicable`/
  `not_measured`.
- **Duplication screen report**: representation, threshold and status, pairs with resemblance, containments and
  `flagged`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted palette violations and signature misses in the test albums are reported with the right
  track and part; 0 false flags on clean tracks (`core.r6_album_palette`).
- **SC-002**: For a 6-track album the baseline compares exactly 720 orders; with test readings built so that the
  lowest and the highest `classic-v1` score are each reached by at most 1% of the orders, the known best order (lowest
  score) scores percentile >= 99 and the known worst (highest score) <= 1; sampled baselines are identical on rerun
  (`core.r6_album_arc_shuffle`).
- **SC-003**: The planted transposed copy pair is flagged and no unrelated pair is; every report states the threshold
  and its status (`core.r6_album_dup_screen`).
- **SC-004**: The three named tests pass in the Release and the Qt-free core builds.

## Assumptions

- Album fixtures are built in the tests from the frozen R6-004 songs (compiled with seed 20261203) with planted
  programs, chords and copies; no music is copied from outside.
- The duplication screen uses the `interval` representation of MG-743 on whole songs; that representation is built on
  the MG-687 all-voices line extraction, which is how this feature "queries the R6-019 fingerprints" (clarification
  Q2). The 0.5 default is provisional and uncalibrated.
- The arc baseline seed defaults to 20261203.
- The studio arc command and the frozen order-profile catalogue document are MG-702; this feature ships the library.

## Dependencies

- MG-629 album layer, MG-630 album metrics, MG-687 all-voices fingerprints, MG-743 near-duplicate representations.
