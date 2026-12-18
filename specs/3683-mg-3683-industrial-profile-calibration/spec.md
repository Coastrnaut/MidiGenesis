# Feature Specification: Industrial weight profile v2, calibrated beside v1 (MG-3683)

**Feature Branch**: `feat/mg-3683-3688`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Owner decision 221 and the ledger acceptance for MG-3683: "A calibration plan agreed with research (round 10
Q46) names its sources, the dev population and the held-out check; the new profile is versioned (industrial-v2) beside
v1, never replacing v1 scores in place; every CHART result names its profile version; planted tests show v1 scores
byte-identical and v2 scores reproducible". Lead guard rail: funk numbers and every existing industrial score stay
byte-identical under v1, proven by a migration test; private charts are read only to derive tables and hashes.

## Background

The industrial weight profile (v1) was authored on 16 Dec from a research proposal with "genre sources open". It reuses
the common terms with targets inherited from no industrial source, so its numbers say little about industrial music.
Research answered round 10 Q46 with a calibration method (research-factory-experiments.md, addendum of 17 Dec):

1. A seeded split of the industrial titles by title: half to calibrate, half to check. The seed and both lists are posted
   before anything is calibrated. Pilot titles and R2 titles are excluded.
2. Targets come from the industrial FORMAT document where it states the style; otherwise the calibration split's median
   is the target and its inter-quartile range (IQR) the tolerance, labelled "typicality vs the historical industrial
   cohort".
3. Robust scaling per term (median and IQR on the calibration split). Equal weights unless a weight is predeclared with
   a reason. No weight is tuned to move titles over 90.
4. A gameability gate on the check split (R7 operators C1-C8), run by research.
5. Stability: byte-identical rescoring across two runs and two builds.
6. The check split's distribution is reported; "90" for industrial is a convention only.
7. Freeze: the profile hash and calibration report are posted before any pilot or batch song is scored with v2; any
   change makes a new version. Research signs the freeze separately.

The FORMAT document (industrial/cli/FORMAT.md) describes chart syntax only; it states no style value for any scored term.
Every v2 target is therefore a typicality target. Research also ruled (18 Dec) that the album-1 render kit full5 is the
primary kit for every sound or range judgment of the 200 titles, including this calibration.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Which population is calibrated? → A: the 200 industrial titles of album-1 checkpoint 01 (charts read privately, by
  path, never committed), minus the excluded titles. The predeclared seed is 3683. Research has not named an R2 title
  list and no pilot title is fixed yet, so the first run excludes none; the command takes an exclusion list so research
  can rerun with its list, which makes a new split and (if frozen) a new version.
- Q: Which terms does v2 score? → A: v1's positive-weight terms, each with equal weight. A term that is unknown on more
  than half of the calibration split is excluded and listed with its unknown count (expected: harmony.chord_tone_ratio,
  longform.energy_arc_fit, longform.theme_recurrence).
- Q: How does a term score under v2? → A: distance outside the tolerance band, scaled by the IQR:
  `fit = clamp(1 - max(0, |value - median| - IQR/2) / IQR, 0, 1)`. A value inside the middle half of the calibration
  split scores 1; a value one IQR beyond the band scores 0. An IQR below 0.01 is raised to 0.01 so a near-constant term
  cannot divide by zero; the raised value is recorded.
- Q: Where does the lead lane come from? → A: the pinned lead-lane map (MG-3684). A title the map lists as unknown is
  calibrated without a lead and listed as such.
- Q: How do readers know which profile a CHART number came from? → A: every chart analysis composite names its profile
  version: "<name>-v1" for the built-in profiles, and "industrial-v2" plus the profile file's sha256 for v2.
- Q: Does the score-bounds search (suggest) support v2? → A: no. Its bounds assume raw or point-target terms. It refuses
  a profile with tolerance bands with a named error until a later feature adds the bound.
- Q: Is v2 selected for industrial songs by default? → A: no. `industrial` stays v1. v2 is chosen by name
  (`industrial-v2`). Selection by genre is MG-3688, and v2 is provisional until research signs the freeze.
- Q: How are the median and quartiles computed? → A: linear interpolation between order statistics (the common
  "type 7" rule: position (n-1)p on the sorted known values), so hand checks are simple and the result is unique.
- Q: How is the seeded split drawn? → A: each included title gets the key sha256("<seed>:<title>"); titles sorted by key
  (ties by title) and the first ceil(n/2) go to calibrate, the rest to check. The rule depends only on the seed and the
  names, and research can recompute it by hand.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Calibrate an industrial profile from the album titles (Priority: P1)

An engineer runs one calibration command over the list of industrial charts. It splits the titles by the seed, measures
each term on the calibration half, and writes the v2 profile document, the split and a calibration report. Research
reviews the split, the targets and the check-split distributions before signing.

**Why this priority**: the profile is the whole deliverable; without it nothing else in this feature has data.

**Independent Test**: run the command twice on planted fixture charts with the same seed; the profile, split and report
are byte-identical, and the medians and IQRs equal hand-computed values.

**Acceptance Scenarios**:

1. **Given** a title list and seed 3683, **When** calibrate runs, **Then** the split lists every included title exactly
   once, the halves differ in size by at most one, and the split depends only on the seed and the title names.
2. **Given** a term unknown on more than half of the calibration split, **When** calibrate runs, **Then** the term is
   excluded and listed with its unknown count, and it has no weight in v2.
3. **Given** the same inputs, **When** calibrate runs twice, **Then** the three outputs are byte-identical.
4. **Given** an exclusion list, **When** calibrate runs, **Then** the excluded titles appear in no split half and are
   listed in the report.

### User Story 2 - Score a chart with v2 beside v1 (Priority: P1)

A reviewer analyses a chart with `industrial-v2` and gets a composite built from the calibrated bands, while the same
chart under `industrial` still gives exactly yesterday's v1 number.

**Why this priority**: the guard rail: v1 numbers (funk and industrial) must not move.

**Independent Test**: planted charts scored under every built-in profile before and after this feature give
byte-identical results (apart from the added profile-version field), and v2 scores equal hand-computed values.

**Acceptance Scenarios**:

1. **Given** the funk and industrial fixture charts, **When** analysed with their v1 profiles, **Then** every metric and
   composite value is byte-identical to the pinned pre-feature values.
2. **Given** a planted chart and the committed v2 profile, **When** analysed with `industrial-v2`, **Then** each term's
   fit follows the band formula and the composite equals the hand-computed value.
3. **Given** any chart analysis, **When** the report is read, **Then** the composite names its profile version.

### User Story 3 - Refuse what v2 cannot honestly support (Priority: P2)

A score-bounds request with `industrial-v2` is refused with a named error instead of returning bounds computed with the
wrong per-term formula.

**Independent Test**: suggest with `--weights industrial-v2` exits with the named code; with `industrial` it is
unchanged.

**Acceptance Scenarios**:

1. **Given** a chart, **When** suggest runs with a banded profile, **Then** it refuses with "Banded profiles unsupported".

### Edge Cases

- A title in the list whose chart cannot be read or parsed: the calibration stops and names the title; it never
  silently drops a title from the split.
- A duplicate title in the list: refused.
- A term known on the calibration split but unknown for a scored chart: excluded from that chart's composite as today
  (coverage falls), never guessed.
- An IQR of 0 (every calibration value equal): the scale floor 0.01 applies and is recorded.
- A v2 profile file whose sha256 does not match the manifest: the build refuses it (the resource manifest check), so
  no binary carries an unpinned profile.
- A profile document that is malformed (missing term fields, a negative scale): loading it fails with
  `score.unknown_profile` naming the reason, never a silent fallback to v1.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A calibration command MUST take a list of (title, chart path) pairs, the dialect `industrial`, the base
  profile `industrial`, a seed and an optional exclusion list, and write three outputs: the profile document, the split
  and the calibration report.
- **FR-002**: The split MUST be a deterministic function of the seed and the title names only (sha256 of
  "<seed>:<title>", ascending, first ceil(n/2) to calibrate): each included title is placed in exactly one half.
- **FR-003**: The lead lane of each title MUST come from the pinned lead-lane map (MG-3684); a title the map marks
  unknown is measured without a lead and listed as such in the report.
- **FR-004**: For each of v1's positive-weight terms, the report MUST give the calibration split's known count, unknown
  count, median, first and third quartile (linear interpolation, position (n-1)p) and IQR; a term unknown on more than half of the calibration split MUST be
  excluded and listed.
- **FR-005**: Each kept term MUST get equal weight, its target set to the median, its tolerance band to the middle half
  (IQR) and its scale to max(IQR, 0.01); each term records its origin as "typicality vs the historical industrial
  cohort (calibration split median, IQR)" because the FORMAT document states no target for it.
- **FR-006**: The profile document MUST name its version `industrial-v2`, the seed, the split lists, the excluded titles and terms, and the sha256 of every input (chart list,
  each chart, the lead-lane map, the FORMAT document) and the base profile.
- **FR-007**: The calibration report MUST give the v1 and v2 composite distributions (count, min, quartiles, max) on the
  check split, and state that "90" for industrial is a convention.
- **FR-008**: Identical inputs MUST give byte-identical outputs across runs.
- **FR-009**: The calibrated profile MUST be committed as a pinned resource and loadable by the name `industrial-v2`;
  the name `industrial` MUST keep selecting v1.
- **FR-010**: Under a banded profile, a term's fit MUST be `clamp(1 - max(0, |value - target| - tolerance) / scale, 0,
  1)` with tolerance = IQR/2; under every other profile the existing per-term rule MUST be unchanged.
- **FR-011**: Every chart analysis composite MUST name its profile version (`<name>-v1` for the built-in profiles,
  `industrial-v2` for v2) and, for a resource profile, the profile file's sha256.
- **FR-012**: Score-bounds (suggest) MUST refuse a banded profile with the error "Banded profiles unsupported".
- **FR-012a**: The headroom report MUST score each term with the same per-term rule as the composite (FR-010), so its
  numbers agree with the analysis under every profile; for v1 profiles its output is unchanged.
- **FR-013**: No private chart, MIDI or Music file MUST be committed; only the derived profile, split, report tables and
  hashes.
- **FR-014**: The calibration MUST be available offline, with no provider contact, and MUST NOT need Qt.

### Key Entities

- **Profile document (`industrial-v2`)**: version, base profile, per-term weight, target, tolerance, scale and
  origin, excluded terms with unknown counts, seed, split lists, excluded titles, input hashes.
- **Split**: seed, sorted calibration titles, sorted check titles, excluded titles.
- **Calibration report**: per-term statistics on the calibration split; v1 and v2 composite distributions on the check
  split; the convention note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every built-in profile, the planted funk and industrial fixtures give byte-identical metric and
  composite values before and after this feature (migration test).
- **SC-002**: Two calibration runs on the same inputs give byte-identical profile, split and report.
- **SC-003**: v2 composites on planted charts equal hand-computed values to 1e-12.
- **SC-004**: 100% of chart analysis results name a profile version.
- **SC-005**: The committed profile lists all 200 album titles in exactly one of calibrate, check or excluded, and
  carries the hashes of all inputs.
- **SC-006**: The committed repository holds no private chart content (only names, hashes and derived numbers).

## Assumptions

- The calibration runs on the 200 charts of industrial/cli/built (the album-1 checkpoint 01 sources); their MIDI hashes
  equal the rendered status table, so they are the charts the renders used.
- Research's gameability gate (step 4) and its freeze signature are outside this feature. The freeze state is not stored in
  the profile file (that would change its hash): research's signature names the file's sha256, and until it exists the
  analysis reports v2 as provisional.
- Two-build stability (step 5) is shown by the gate build and the slot build producing the same profile bytes; this
  feature provides the byte-identical rerun.
- Genre-based selection of v2 is MG-3688.
