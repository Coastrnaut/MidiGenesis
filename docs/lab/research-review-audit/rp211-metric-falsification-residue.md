# RP-211 Metric-falsification residue: pre-registered list, planted cases and result shell

Date: 2026-12-10 (EST). Status: **pre-registered, before T6**. Feature: `specs/rp-211-metric-falsification-residue/`.

Outcome-blind statement: this record was written with no read of any run folder, cells file, lane log result field,
rulings-2026-12-10.md, or any result of E04, E41, E64 or another entry. The residue and every expected direction come
from registered designs, the metric cards and construction only. Metrics are guards, not quality judgements: no row
of this record is a quality claim.

## 1. Sources and residue rule

| Source | Pin |
|---|---|
| rev12-metric-validity.md §5, §8.2, §8.6, §8.7 (124 registry metrics; 21 named) | 781f6bced, sha256 47a235d57556043d2666f42c8c6c750a7d9e75be2a3e66148e7c26a550c8d288 |
| E64 expected movers, `tools/evidence/entries/e64.cpp:57-69` | 3190b5597, blob b18e621b90da329172c3313fe8adb268ee21ec6a |
| steer12-opp-01-09.md OPP-08 §3-§5 (limit to shown/reported metrics; one planted pair per metric, direction from research) | in tree |
| steer12-6-research-input.md row 10 (residue of E04/E41/E64) | in tree |

Residue rule: the registry metrics named directly by the manuscript, a composite (C_F, C_W) or an RC1 primary (rev12
§8.2), minus those already given a planted directional contrast by design in a registered entry. Only E64's expected
movers qualify (graded planted perturbations with a stated mover list). E41 tests invariance relations and E04 tests
detectors; neither gives a per-metric directional contrast, so neither removes a metric. MG-1102..1107 work at the
composite, lock and edit-cost level and remove none. No entry result was read or used.

## 2. Residue list (19) and exclusions

| Row | Metric | Kind | Unit | Named by (rev12 §8.2) |
|---|---|---|---|---|
| R01 | harmony.chord_tone_ratio | conformance | ratio 0..1 | X6, X7 objective, C_F, C_W |
| R02 | melody.leap_recovery | conformance | ratio 0..1 | X6, C_F; classical C_W |
| R03 | interval.gap_fill | conformance | share of leaps | X6, C_F |
| R04 | rhythm.accent_alignment | conformance | ratio 0..1 | X6, C_F; rock C_W |
| R05 | melody.stepwise_ratio | descriptor | ratio 0..1 | X6, C_W |
| R06 | melody.motif_recurrence | descriptor | ratio 0..1 | X6, X7 objective, C_W |
| R07 | melody.interval_entropy | descriptor | normalised bits 0..1 | X6 |
| R08 | melody.phrase_development | conformance | ratio 0..1 | X6; classical C_W |
| R09 | harmony.cadence_strength | conformance | ratio 0..1 | C_W |
| R10 | rhythm.groove_consistency | descriptor | ratio 0..1 | C_W (progressive_trance) |
| R11 | arrangement.role_separation | conformance | ratio 0..1 | C_W, X7 objective |
| R12 | arrangement.register_collisions | descriptor | ratio 0..1 | X7 objective (negated) |
| R13 | arrangement.section_contrast | descriptor | ratio 0..1 | C_W (profiles) |
| R14 | longform.energy_arc_fit | conformance | ratio 0..1 | manuscript (MG-287 objective) |
| R15 | longform.theme_recurrence | conformance | ratio 0..1 | manuscript 3.7, C_W |
| R16 | longform.final_resolution | conformance | binary 0/1 | C_W |
| R17 | expression.velocity_range | descriptor | ratio 0..1 | C_W |
| R18 | seam.cadence_at_boundary | descriptor | share of boundaries | E17 primary, E29 secondary |
| R19 | song.melody_chord_tone_time | guard | share of melody note time | E29 chord-fit rule |

Excluded named metrics (2): harmony.scale_alignment and rhythm.meter_coherence, both E64 expected movers (displace,
transpose; jitter) at e64.cpp:57-69. Out of scope: the other 103 registry metrics (124 - 21), which no manuscript
claim, composite or RC1 primary names (OPP-08 §3: guards nobody optimises). A metric joins only by a dated amendment
below, before the run.

## 3. Planted cases (C01..C19)

Shared conventions: 4/4, 120 bpm, C major declared, 480 ticks per quarter, chord map written in the MGL plan; "A" is
the base, "B" the planted version; only the named field changes unless "side effects" says otherwise. Each base is
built with room in the expected direction (its hand-counted value is not at the bound). The independent check is a
hand count from the fixture text by research using the card definition in rev12 §8.2 (never the metric's code), plus
the MG-1047 independent port where engineering confirms it covers the metric (handoff E3).

| Case | Metric | Base A | Edit to B | Construct change by construction | Expected B - A | Hand count A → B | Side effects | rev12 blind spot touched |
|---|---|---|---|---|---|---|---|---|
| C01 | chord_tone_ratio | 8 bars, chords C F G C (2 bars each), melody quarters; 16 on-beat notes, 8 chord tones | the 8 on-beat non-chord tones moved to the nearest chord tone; off-beat notes unchanged | more on-beat notes in the sounding chord | + | 0.50 → 1.00 | intervals change | reads the plan's chord map (plan conformance) |
| C02 | leap_recovery | melody with 4 leaps of 5-7 semitones, each followed by a step in the same direction | the step after each leap reversed (contrary step, 1-2 semitones) | leaps recovered by contrary step | + | 0/4 → 4/4 | contour, stepwise share unchanged | a line with no leaps scores the maximum (base keeps leaps) |
| C03 | gap_fill | 4 leaps of 7 semitones, each followed by three steps continuing the same way | the three following intervals go back by at least 4 semitones net | leaps filled by contrary net motion | + | 0/4 → 4/4 | none intended | sum is net motion, not contrary moves only |
| C04 | accent_alignment | 2 tracks, every note velocity 80 | on-beat notes velocity 110, off-beat 70 in both tracks | louder on-beat than off-beat | + | 0.50 → 0.50 + 40/64 clamp = 1.00 | velocity_range rises | every track counts (A2); 6/8 avoided |
| C05 | stepwise_ratio | 16-note line of thirds and fourths, 4 of 15 intervals steps | 8 more intervals turned to steps (same direction) | more steps | + | 4/15 → 12/15 | interval_entropy, leap_recovery move | repeated notes count 0 (none used) |
| C06 | motif_recurrence | 17-note line, no interval 4-gram repeated | bars 3-4 repeat bars 1-2 intervals transposed up a fourth | recurring interval 4-grams | + | 0 → > 0 (hand count in fixture notes) | stepwise share may move | exact and rhythm-blind; no repeated notes used |
| C07 | interval_entropy | 24 intervals all ±2 | intervals spread evenly over sizes 0..12 (about 2 each) | more interval-size variety | + | 0 → close to 1 (hand count) | stepwise_ratio falls | no quality direction; X6 direction misassigned |
| C08 | phrase_development | 8 bars, four identical two-bar segments (similarity 1.0, outside [0.25, 0.95)) | segments 2 and 4 alter about half the positional intervals | consecutive segments related but changed | + | 0/3 → hand count of pairs inside the band (planned 3/3) | motif_recurrence falls | band is a fixed design choice |
| C09 | cadence_strength | 4 sections, each section's last chord-map chord G (V) | last chord of every section set to C (I) | sections end on the tonic | + | 0/4 → 4/4 | final_resolution 0 → 1 | chord map only, never notes; mode-blind |
| C10 | groove_consistency | 8 bars, each bar a different sixteenth onset set | every bar uses bar 1's onset set | consecutive bars share onsets | + | mean Jaccard < 1 → 1.0 | density per bar may change | a loop scores 1.0 (that is the construct) |
| C11 | role_separation | 2 pitched tracks, both median pitch 60 | track 2 transposed down 12 (median 48) | wider register spacing | + | 0 → 12/24 = 0.5 | register_collisions fall | single track or 24+ spread saturates (avoided) |
| C12 | register_collisions | pad around 48, melody around 72, overlapping in time | pad moved to within 1 semitone of melody notes while they overlap | more near-pitch overlaps between tracks | + | 0 → hand count share | role_separation falls | no timbre or masking |
| C13 | section_contrast | 2 sections of 4 bars, 8 onsets in every bar | section 2 bars alternate 4 and 12 onsets | onset density varies inside a section (card: CV of notes starting per bar per section) | + | 0 → > 0 | groove_consistency falls | density only; needs two sections (met) |
| C14 | energy_arc_fit | 3 sections, planned energy 0.2, 0.5, 0.9; onsets per bar 12, 8, 4 | onsets per bar 4, 8, 12 | realised density follows the plan | + | (r = -1) 0 → (r = +1) 1 | section_contrast unchanged | plan conformance; flat plan avoided |
| C15 | theme_recurrence | 4 sections, one recorded motif tagged in section 1 only | the tagged motif placed in all 4 sections | motif recurs across sections | + | 0.25 → 1.00 | note content changes | reads motif tags; unknown for untagged MGL (needs a released tagging path, handoff E4; else undefined) |
| C16 | final_resolution | last chord-map event G (V) | last event C (I) | song ends on the tonic | + | 0 → 1 | cadence_strength of last section | chord map only; last chord placed before the last note-off |
| C17 | velocity_range | all pitched velocities 80 | velocities spread evenly 40..120 | wider dynamic range | + | 0 → about 0.57 (hand count of 5th-95th percentile) | accent_alignment may move | notated velocity, not loudness |
| C18 | cadence_at_boundary | 3 sections; notes before each interior boundary realise ii (D F A) then IV | notes before each boundary realise V then I (G B D → C E G) | authentic cadence at each interior boundary | + | 0/2 → 2/2 | chord_tone metrics may move | half cadence counts as full; one key per song |
| C19 | melody_chord_tone_time | melody with half its note time on non-chord tones (durations equal) | non-chord-tone notes moved to the nearest chord tone, durations kept | more melody time on chord tones | + | 0.50 → 1.00 | intervals change | circular with the chord map; notes crossing a chord change avoided |

Directions are all "+" by construction (B built to raise the construct). This is deliberate: one direction per case
keeps the rule simple; the reverse pair (B → A) is the same case read backwards and is not a second test.

## 4. Scoring rule and command

- Binary: the released bin-root `studio` (path and sha256 from engineering at T6, handoff E1). No build.
- Command: `studio analyze --all --mgl <fixture> --seeds 1 --json` (exact flags confirmed from the released catalog
  at T6, handoff E2), run twice per fixture; the two outputs must be byte-identical, else the row is "undefined: not
  repeatable". A and B use the identical command. 0 USD, offline.
- Verdict per metric: B - A > 1e-9 → "holds on this case"; B - A <= 1e-9 (no move or the opposite move) →
  "falsified on this case", with what the metric missed; "unknown" or null on either side → "undefined" with the
  reason. Never "valid", never a quality statement.
- A fixture refused by the binary is fixed and re-hashed (new hash recorded here) before any scoring.
- A metric absent from the released registry at T6 is reported "not in released registry"; no substitute metric is
  scored. A metric named by the 400 USD study's locked design joins the list only by a dated amendment below, before
  the run.

## 5. Fixtures (filled when written and validated, task T007, after T6)

| Case | A path | A sha256 | B path | B sha256 | Validated (rc 0) |
|---|---|---|---|---|---|
| C01..C19 | `docs/lab/research-review-audit/rp211-fixtures/cNN-a.mgl` | ____ | `.../cNN-b.mgl` | ____ | ____ |

## 6. Results (filled after T6, task T010)

Binary sha256: ____. Command line: ____. Run date (EST): ____.

| Case | Metric | A | B | B - A | Repeat identical | Verdict |
|---|---|---|---|---|---|---|
| C01 | harmony.chord_tone_ratio | ____ | ____ | ____ | ____ | ____ |
| C02 | melody.leap_recovery | ____ | ____ | ____ | ____ | ____ |
| C03 | interval.gap_fill | ____ | ____ | ____ | ____ | ____ |
| C04 | rhythm.accent_alignment | ____ | ____ | ____ | ____ | ____ |
| C05 | melody.stepwise_ratio | ____ | ____ | ____ | ____ | ____ |
| C06 | melody.motif_recurrence | ____ | ____ | ____ | ____ | ____ |
| C07 | melody.interval_entropy | ____ | ____ | ____ | ____ | ____ |
| C08 | melody.phrase_development | ____ | ____ | ____ | ____ | ____ |
| C09 | harmony.cadence_strength | ____ | ____ | ____ | ____ | ____ |
| C10 | rhythm.groove_consistency | ____ | ____ | ____ | ____ | ____ |
| C11 | arrangement.role_separation | ____ | ____ | ____ | ____ | ____ |
| C12 | arrangement.register_collisions | ____ | ____ | ____ | ____ | ____ |
| C13 | arrangement.section_contrast | ____ | ____ | ____ | ____ | ____ |
| C14 | longform.energy_arc_fit | ____ | ____ | ____ | ____ | ____ |
| C15 | longform.theme_recurrence | ____ | ____ | ____ | ____ | ____ |
| C16 | longform.final_resolution | ____ | ____ | ____ | ____ | ____ |
| C17 | expression.velocity_range | ____ | ____ | ____ | ____ | ____ |
| C18 | seam.cadence_at_boundary | ____ | ____ | ____ | ____ | ____ |
| C19 | song.melody_chord_tone_time | ____ | ____ | ____ | ____ | ____ |

## 7. Verdict (filled after T6)

Counts: holds on this case ____ / falsified on this case ____ / undefined ____ (of 19). Each falsified metric is
handed to engineering with its case, values and fixture hashes (handoff). One planted case can falsify a metric on
that case; it cannot show the metric valid, and no count here is a quality claim.

## Amendments

None.
