# Feature Specification: Whole-melody metrics

**Feature Branch**: `feat/mg-617-whole-melody-metrics` (spec slug `617-mg-617-whole-melody-metrics`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-617 Whole-melody metrics: Score melody metrics over all melody tracks merged or per
section instead of the first LEAD track, say so when no lead exists, and allow `IN <SECTION> { THEME ... }` so one
track carries verse and chorus themes (research EP-20). Acceptance: whole-song melody metrics over all melody tracks
merged match the lab reference docs/lab/songs2/melody.py (stepwise, interval entropy, range) within 0.02, and editing a
chorus theme changes them; a song without a lead reports that instead of zeros; grammar, formatter and docs cover the
new form with round-trip tests. Preserve existing functionality and approved Round 4 decisions."

**Evidence**: docs/lab/engineering-plan.md EP-20; docs/lab/songs2/NOTES.md (finding 1 "Melody metrics see one track",
finding 2 "No per-section THEME override"); docs/lab/songs2/melody.py (lab reference calculation);
docs/round5/research/song-craft-register.md (MG-617 row).

## Clarifications

### Session 2026-12-03

Resolved autonomously by the agent with documented, reversible defaults (no owner blocker).

- Q: Which metrics follow the new merged melody line: only the eight baseline melody metrics, or every metric family that reads the shared melody line? → A: Every metric that reads the shared melody line (baseline melody.* plus the interval, development, expressive, form and harmonic families that call it), so there is one melody authority.
- Q: In a section with an override THEME, does the override theme replace the track's ENGINE in that section? → A: Yes; the more specific override wins over the track ENGINE, but an override with both ENGINE and THEME uses the engine and reports the THEME as ignored.
- Q: Where does the analysis say which melody it scored? → A: In each melody metric explanation (suffix naming the source and, without a lead, "no Lead-role track") and as a `melodySource` object (kind, tracks, note) in the `analyze` JSON.
- Q: Which notes make a track a "theme track" when there is no lead? → A: A non-empty pitched track whose role is not Bass and that has at least one note tagged with a theme or motif id.
- Q: How is a merged range above two octaves reported? → A: range usage stays clamped to 0..1; the explanation gives the raw semitone range so the lab value (raw/24) is reproducible.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The whole melody is scored (Priority: P1)

A songwriter (person or AI) writes a song whose melody is split over several melody tracks (for example a verse vocal
track and a chorus vocal track, or a lead that only plays in the hooks plus another that plays in the verses). When the
song is analyzed, the melody metrics (stepwise motion, interval entropy, range and the other melody descriptors)
describe the melody of the whole song, not only the first melody track. Editing the chorus melody changes the numbers.

**Why this priority**: the lab found that a rewritten chorus melody "did not move the metrics at all" because only the
first lead track was read; any AI loop that uses melody metrics as guards is blind to most of the melody.

**Independent Test**: compile a plan with two lead tracks (verse theme and chorus theme), analyze it, compare stepwise,
interval entropy and range to the lab reference calculation over the same tracks; then change the chorus theme and see
the metrics change.

**Acceptance Scenarios**:

1. **Given** a song with two Lead-role tracks playing different sections, **When** it is analyzed, **Then** stepwise
   ratio, interval entropy and range usage equal the lab reference values over both tracks merged within 0.02.
2. **Given** the same song, **When** only the chorus theme is edited and the song is recompiled and analyzed, **Then** at
   least one of those three metrics changes.
3. **Given** a song with a single Lead-role track, **When** it is analyzed, **Then** the melody metrics are the same as
   before this feature.

---

### User Story 2 - The analysis says which melody it scored (Priority: P1)

A person reading the analysis learns which tracks formed the melody, and when the song has no Lead-role track the
analysis says so explicitly (and what it scored instead) rather than silently scoring some other track or showing zeros.

**Why this priority**: the cinematic lab song had no Lead-role track; the product scored an octave-doubled string part
without saying so.

**Independent Test**: analyze a song without a Lead-role track and read the melody metric explanations and the melody
source report.

**Acceptance Scenarios**:

1. **Given** a song with no Lead-role track whose melody is written as themes on brass and string tracks, **When** it is
   analyzed, **Then** the report states that there is no Lead-role track and names the theme tracks that were merged.
2. **Given** a song with no Lead-role track and no theme tracks, **When** it is analyzed, **Then** the report states that
   there is no Lead-role track and names the single track scored instead.
3. **Given** a song with no pitched notes, **When** it is analyzed, **Then** the melody metrics are unknown with the
   reason "no melody track", never 0.

---

### User Story 3 - One track carries verse and chorus themes (Priority: P2)

A plan author writes `IN CHORUS { THEME HOOK }` inside a track so one instrument plays its verse theme by default and a
different theme in the chorus, instead of declaring one track per theme.

**Why this priority**: the lab had to split one voice into VOX_VERSE and VOX_CHORUS tracks; this is the root cause of the
split melody in story 1 and doubles the track count.

**Independent Test**: validate, format, convert to JSON and back, and compile a plan that uses the new override.

**Acceptance Scenarios**:

1. **Given** `TRACK VOX { ROLE LEAD; THEME VERSE_TUNE; IN CHORUS { THEME CHORUS_TUNE } }`, **When** it is compiled,
   **Then** the chorus section of VOX plays CHORUS_TUNE and the other sections play VERSE_TUNE, and the chorus notes are
   tagged with CHORUS_TUNE.
2. **Given** that plan, **When** it is formatted, **Then** the output contains `IN CHORUS { THEME CHORUS_TUNE }` and
   formatting the output again gives identical text; the JSON form round-trips to the same document.
3. **Given** `IN CHORUS { THEME MISSING }`, **When** it is validated, **Then** an unknown-reference error names the theme.
4. **Given** a track with an ENGINE and `IN CHORUS { THEME HOOK }`, **When** it is compiled, **Then** the chorus plays the
   theme and the other sections use the engine.

---

### Edge Cases

- Two melody tracks start notes at the same tick: the higher note is kept (top note per onset across all melody tracks),
  the same rule the lab reference uses.
- Octave doublings of a theme raise the range above two octaves: range usage stays clamped to 1 as a normalized metric,
  and the explanation gives the raw range in semitones so the lab value can still be compared.
- A Bass-role track that plays a theme is never treated as melody.
- An override with both ENGINE and THEME: the engine wins in that section and the compiler reports that the THEME is
  ignored (same rule as at track level).
- An override THEME naming a PHRASE is accepted (a track THEME may already name a phrase).
- An override THEME in a section the track does not play is reported like any other override of an inactive section:
  validation fails with `mgl.arr.inactive_section` naming the track and section (hint: add the section to SECTIONS or
  remove the override).
- An override that sets both THEME and MUTE: the cell is muted, so the section plays nothing and no notes are tagged
  with that theme there; the theme name is still validated (an unknown name is still an error).
- PARAM in an override that also sets THEME and no ENGINE: the parameters have no engine to apply to and are reported as
  in the existing "params without engine" rule only when neither the track nor the block has an engine.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The melody line used by all melody metrics (every metric family that reads the shared melody line) MUST be built from every non-empty pitched Lead-role track,
  merged, keeping the highest note at each onset.
- **FR-002**: When there is no Lead-role track, the melody line MUST be built from every non-empty pitched non-Bass track
  that plays a theme (at least one note tagged with a theme or motif id), merged the same way. Bass-role tracks are
  excluded even when they play a theme because a bass riff or ostinato is the bottom of the texture, not the tune;
  merging it with top-note-per-onset would let bass notes fill gaps in the melody and widen its range, and the lab
  reference comparison (`docs/lab/songs2/melody.py` run on the track sets listed in
  `.autonomy/evidence/MG-617/reference-compare.txt`) uses lead, vocal, brass and string tracks, never a bass track.
- **FR-003**: When there is neither, the melody line MUST fall back to the previous rule (the pitched track with the
  highest mean pitch) and say so.
- **FR-004**: The analysis MUST report the melody source: its kind (lead tracks, theme tracks, fallback track, none), the
  track names, and a sentence that states "no Lead-role track" whenever none exists; the melody metric explanations MUST
  carry that statement, and the `analyze` output MUST include it as a `melodySource` object.
- **FR-005**: With no melody material the melody metrics MUST be unknown with a reason, never a value of 0.
- **FR-006**: Whole-song stepwise ratio, interval entropy and range usage MUST match the lab reference calculation over
  the same merged tracks within 0.02 on the lab songs that have Lead-role or theme tracks. The lab reports range usage
  unclamped as (highest - lowest) / 24, while the product metric is min((highest - lowest) / 24, 1); when the merged
  range exceeds 24 semitones (for example octave-doubled themes) the comparison uses the raw semitone range the
  explanation reports, divided by 24, so the two requirements do not conflict. The comparison is recorded in
  `.autonomy/evidence/MG-617/reference-compare.txt`.
- **FR-007**: MGL MUST accept `THEME <name>` inside an `IN <SECTION> { ... }` track override; the parser, formatter, JSON
  form, JSON schema, coverage matrix and the MGL docs MUST cover it.
- **FR-008**: Validation MUST report an unknown theme or phrase named in an override.
- **FR-009**: The compiler MUST tile the override theme in that section (with the theme tag on its notes) and keep the
  track theme or engine in the other sections; preview and theme retiling MUST use the same per-section theme.
- **FR-010**: Plans without the new form MUST compile to byte-identical output; pinned MIDI hashes MUST not change.
- **FR-011**: The metric registry formula and scope text for affected metrics MUST describe the new melody line and the
  generated metric docs MUST be regenerated.

### Non-functional Requirements

- **NFR-001**: All logic stays in the Qt-free, network-free core.
- **NFR-002**: Analysis cost stays linear in the number of melody notes (merging is a single ordered map).
- **NFR-003**: Deterministic: the same composition always gives the same melody source and values.

### Non-goals

- Per-section melody metric reports (the acceptance excludes per-section scores as a substitute; deferred).
- A plan keyword to mark arbitrary tracks as melody.
- Changing the gate, the composite weights or any non-melody metric.
- Realizing VARIATION, DEVELOPMENT or other recorded-only fields.

### Error States

- `mgl.sem.unknown_reference` for an unknown override theme (with a nearest-name hint).
- `mgl.parse.duplicate_item` for two THEME items in one override.
- `mgl.compile.unrealized` note when an override has both ENGINE and THEME.

### Data Ownership

- The plan (MGL document) owns the override theme; the compiled composition owns the notes and their theme tags; the
  analysis owns no data (pure function of the composition). No workspace, persistence or provider change.

### Key Entities

- **Melody source**: kind (lead / theme / fallback / none), ordered track names, explanatory note.
- **Section override**: gains an optional theme name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the lab songs2 plans with Lead-role or theme melody tracks, the three reference metrics match the lab
  calculation within 0.02 (all compared values).
- **SC-002**: Editing only the chorus theme of a two-track melody changes at least one of the three metrics.
- **SC-003**: 100% of analyses of songs without a Lead-role track state that fact.
- **SC-004**: Format, JSON and parse round trips of plans with the new override are identical on repeat.
- **SC-005**: These pins stay unchanged and are asserted by their existing tests: the corpus MIDI pins in
  `tests/fixtures/mgl/corpus/corpus.json` (`test_mgl_corpus`), the compiler reference digest in
  `tests/fixtures/mgl/compile/oracle.json` (`test_mgl_compiler`) and the frozen metric baseline
  `tests/fixtures/metrics/baseline_v1.txt` (`core.metric_baseline`). Every other pinned hash or fixture that changes
  (for example the MGL JSON schema hash and revision, the model reference hash, MCP interop fixtures, regenerated docs)
  is listed in `.autonomy/evidence/MG-617/hash-changes.md` with its old value, new value and reason.

## Assumptions

- "Melody tracks" means Lead-role tracks; without them, the tracks playing themes (the lab cinematic song's brass and
  string theme tracks). This matches the lab's choice of tracks for melody.py.
- Whole-song merged metrics replace the first-lead metrics under the same metric ids (no new ids), because the scope
  says "instead of the first LEAD track"; single-lead songs are unaffected.
- Predecessor MG-616 may not be recorded yet; MG-615 (theme tagging) is merged and is relied on for theme tracks.
