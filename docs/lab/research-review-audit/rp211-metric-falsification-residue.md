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
| C01 | `rp211-fixtures/c01-a.mgl` | 5fb115e05e09585810f6b86340181342f8b6ebe8a351122970501807fcd1644e | `c01-b.mgl` | e0055bf2c26dfc6478472105657ea4c450fb67fbccaf8af8095b192859f39177 | yes; notes as written |
| C02 | `rp211-fixtures/c02-a.mgl` | 616e18c5efbe9eae84fd8767cdf511378b1d4a6fbf1c399db7eaab3425ed19ed | `c02-b.mgl` | c5ff3a22dbc16dd2efbe237b09d3a32b6846a36145f054fa127fb7077276a1db | yes; notes as written |
| C03 | `rp211-fixtures/c03-a.mgl` | 6989a378fa60b43784d1782a090894c431d21903af06ae89feb375112af0bdb3 | `c03-b.mgl` | d1817c744b757f2ccc0102f75ad4de149e3b114cef6b295622912e76f77a0898 | yes; notes as written |
| C04 | `rp211-fixtures/c04-a.mgl` | 4df5ec2cd010eae1084fdfa20021c214ddbdce72497da17bfdf534c8003495f9 | `c04-b.mgl` | 5a7cf029096b6fe84639f27fe79cf6de69012ae13003c485bd30e45785c777d5 | yes; notes as written |
| C05 | `rp211-fixtures/c05-a.mgl` | f819bb47bec21e5408b0c7e2b715e5f54ab001ebd4cffbaa0b1ea283bb3c7ba7 | `c05-b.mgl` | 0102756e69ee5e9690bb65467bb609b14074dd90d02a91ea1fa53a537cc4eac7 | yes; notes as written |
| C06 | `rp211-fixtures/c06-a.mgl` | e7b6bb0fdeffa198a089446de4423203e0e173e811d603ccdfa4c84d51d064b2 | `c06-b.mgl` | 603bc15206063a376d3e4f70c1f70079dc1f176ed53f55816297ede5acc82476 | yes; notes as written |
| C07 | `rp211-fixtures/c07-a.mgl` | e131f151416ba3611a61fb7b4f2f594878c0e918d783678959b7a4131f284b35 | `c07-b.mgl` | d5d024d1865f268fd2f81bf9047c57f123e0085a16f2ea70b85740c22c108cde | yes; notes as written |
| C08 | `rp211-fixtures/c08-a.mgl` | 2672436c65bde4bcc9bdc4824ab4e1030498966836a2c46e136be9cde5c4864d | `c08-b.mgl` | d9c233bd13b73c14c961efd985c227adf805cb699918e210d14a648ce8549006 | yes; notes as written |
| C09 | `rp211-fixtures/c09-a.mgl` | f2d1526b369188f771e7f486b2c93e97c4ec1b3c08a0a2e34ba10fb92c9c6f78 | `c09-b.mgl` | d1c462ae1fec8084c2e616d2420bf50ff7cc20c7cab74db0416a7c956fd11683 | yes; notes as written |
| C10 | `rp211-fixtures/c10-a.mgl` | 093faadae9675ebeae2e3832bd3bb84adf67a43ce6c23ed05faffeac75cfb4c1 | `c10-b.mgl` | 0a9eea3e5441f5dea1a5116b6b3facc2fc6e8fd05887fc6fbfa6c8cb48724940 | yes; notes as written |
| C11 | `rp211-fixtures/c11-a.mgl` | 2cf05f8957ebed7e435f7e6d5501f9472ade78bf051829033204861684e3b725 | `c11-b.mgl` | 173b9c7d77ff150a45bb34e18fe6d05086b324fce08db10114244722c39fcab3 | yes; notes as written |
| C12 | `rp211-fixtures/c12-a.mgl` | 12c3562c037bf6985b63432538526bea05f40d5844a4072f03d406547c9b9fa0 | `c12-b.mgl` | 6ff21249f8c6b11fe17edd32af69ff6ed71ec800c9661a055ed70d41947fe6e7 | yes; notes as written |
| C13 | `rp211-fixtures/c13-a.mgl` | ddb11221e469f6685589aaa3687ab40a6af5ff9f7878673444cfeb7815c0f623 | `c13-b.mgl` | ead557c2afcc3ca48e87472405326202531f7f665b7518ddcfad0a5fa75fb973 | yes; notes as written |
| C14 | `rp211-fixtures/c14-a.mgl` | e8c7b36b20b0443e69e70262265006b5ca1ba94a99e33d8fbed8f4a81cf12fee | `c14-b.mgl` | 4648f345c6248ccc62efbbbb314f194e194231eb4a7ef0dd22f58749caab1635 | yes; notes as written |
| C15 | `rp211-fixtures/c15-a.mgl` | c22e9c57ffa8cd6fdfe8d5dd2ffcff7181abb22bcf2c764bd083e83fa181f0e8 | `c15-b.mgl` | 0ee080227e15107ef88fc6d706314369a7f0de2aaf2cfd2acc8ebe9ea8248cfe | yes; notes as written |
| C16 | `rp211-fixtures/c16-a.mgl` | 1d5ebc1b7c58287993b3419069c083b803edc1cd52195871174eb452f727e3b8 | `c16-b.mgl` | adccf97ae9981554ed1d8e526a22a872ebe1b245299509416548548e08302fda | yes; notes as written |
| C17 | `rp211-fixtures/c17-a.mgl` | 9b58773177c998b11d0b85ec87545eb4c6f75d2364fda75b165ddbd6e6b1c3bc | `c17-b.mgl` | 06419d0aaa96b7d729e1fa8692925035239145ea2de06a64c2a29d99048a7e38 | yes; notes as written |
| C18 | `rp211-fixtures/c18-a.mgl` | 14129fa7fd1e433c7d770e90387614ddad2bb63408594f1cb3a49b281e6cb4e1 | `c18-b.mgl` | 491e387b7fedd5576f8d12599c6e2d2edeacdc58d0a88da4acc35f58b56fac1b | yes; notes as written |
| C19 | `rp211-fixtures/c19-a.mgl` | a7f0f0864db8d16378c8510c301404bf63a71947192f30bd729ea7f45a34cbbd | `c19-b.mgl` | bde242932c145f80328a55dd4465a44aff1be0e67eaa91e635c207152648f4c8 | yes; notes as written |
| C13x (extra pair, deviation 003) | `rp211-fixtures/c13x-a.mgl` | 1596fc387ed6b7491c00081f57eeffdb525346e49bae4dfd3c0b47e97b705fc9 | `c13x-b.mgl` | 5872b6d371e4c9a2e26483b8dd67630ad47cc34f027fcb65aaaf5e85e20b6b7a | yes; notes as written |

## 6. Results (filled after T6, task T010)

Filled 2026-12-22 (EST) by RP-313. Fixture and hand-count commit: c984aef6bf. Validation commit: 24fd75dfed.

Binary: the research copy `C:/GIT/MidiGenesis-tmp/chart2/lock-r2/repin-d68d11025a/bin/midigenesis_ws.exe`, not the released
bin-root (deviation 003, reading 2). Binary sha256: 33bab5a161840a323804ceea76719aad73cb709b2dfa1a226562e965a08c5327.
Command line: `studio analyze --all --input <fixture> --json`. Run date (EST): 2026-12-22, 13:37 to 13:39. Each of the 40 files
was run once; all returned 0. The repeat run of section 4 was not made, on the RP-313 brief's instruction, so "repeat
identical" is open for every row. Log (time, file, fixture hash, output hash):
`C:/GIT/MidiGenesis-tmp/research-r/rp313/analyze.log`, sha256 d76c0a705f1c1c9ac767a2766d20355ace1923c216897818cf20c0e16b2e71b7.
Values are rounded to 6 places. "Agrees" is the column of deviation 001 (211-2): A and B both within 0.01 of the hand count of
deviation 003.

| Case | Metric | A | B | B - A | Repeat identical | Verdict | Agrees with hand count |
|---|---|---|---|---|---|---|---|
| C01 | harmony.chord_tone_ratio | 0.5 | 1 | 0.5 | not checked | moved as stated: holds on this case | yes |
| C02 | melody.leap_recovery | 0 | 1 | 1 | not checked | moved as stated: holds on this case | yes |
| C03 | interval.gap_fill | 0 | 1 | 1 | not checked | moved as stated: holds on this case | yes |
| C04 | rhythm.accent_alignment | 0.5 | 1 | 0.5 | not checked | moved as stated: holds on this case | yes |
| C05 | melody.stepwise_ratio | 0.266667 | 0.8 | 0.533333 | not checked | moved as stated: holds on this case | yes |
| C06 | melody.motif_recurrence | 0 | 0.615385 | 0.615385 | not checked | moved as stated: holds on this case | yes |
| C07 | melody.interval_entropy | 0 | 0.991313 | 0.991313 | not checked | moved as stated: holds on this case | yes |
| C08 | melody.phrase_development | 0 | 1 | 1 | not checked | moved as stated: holds on this case | yes |
| C09 | harmony.cadence_strength | 0 | 1 | 1 | not checked | moved as stated: holds on this case | yes |
| C10 | rhythm.groove_consistency | 0.088435 | 1 | 0.911565 | not checked | moved as stated: holds on this case | yes |
| C11 | arrangement.role_separation | 0 | 0.5 | 0.5 | not checked | moved as stated: holds on this case | yes |
| C12 | arrangement.register_collisions | 0 | 0.45 | 0.45 | not checked | moved as stated: holds on this case | yes |
| C13 | arrangement.section_contrast | 0 | 0 | 0 | not checked | did not move: falsified on this case (see 6.1: the case, not the metric) | yes |
| C14 | longform.energy_arc_fit | 0.001692 | 0.998308 | 0.996616 | not checked | moved as stated: holds on this case | yes |
| C15 | longform.theme_recurrence | 0.25 | 1 | 0.75 | not checked | moved as stated: holds on this case | yes |
| C16 | longform.final_resolution | 0 | 1 | 1 | not checked | moved as stated: holds on this case | yes |
| C17 | expression.velocity_range | 0 | 0.566929 | 0.566929 | not checked | moved as stated: holds on this case | yes |
| C18 | seam.cadence_at_boundary | 0 | 1 | 1 | not checked | moved as stated: holds on this case | yes |
| C19 | song.melody_chord_tone_time | 0.5 | 1 | 0.5 | not checked | moved as stated: holds on this case | yes |
| C13x (extra pair, not counted) | arrangement.section_contrast | 0 | 0.333333 | 0.333333 | not checked | moved as stated: holds on this case | yes |

### 6.1 The one failure: C13

`arrangement.section_contrast` did not move because the case was planned wrongly. The code (`src/analysis/analysis.cpp`,
lines 489 to 499 at origin/main 4ed0625108) divides the notes that start in a section by its number of bars and takes the variation
between sections. Alternating 4 and 12 notes per bar keeps the section at 8, so both versions give 0. This was written down in
deviation 003, section 2, before the run. The first result stays and is counted. The extra pair C13x, committed before the run,
moved as stated (0 to 0.333333, equal to its hand count). What the metric misses on C13 is real all the same: it does not see a
change of density inside a section when the section's mean stays the same.

### 6.2 Stability rows (deviation 001, 211-5; descriptive, no verdict)

`rp211-fixtures/stability.csv` holds A, B and B - A of every other listed metric in every pair. The metrics declared unchanged did not
move: C02 `melody.stepwise_ratio` 0.75 and 0.75, `melody.contour_variety` 0.25 and 0.25; C14 `arrangement.section_contrast`
0.408248 and 0.408248. C03 has "none intended", but `melody.leap_recovery` went from 0 to 1, because the first step after each leap also
changes direction. So C02 and C03 do not separate leap recovery from gap filling: in C02 gap filling also went from 0 to 1.

### 6.3 Where the binary differs from the metric cards on this branch

The binary returns "unknown" in three cases where the cards on this branch give a number: `melody.leap_recovery` with no leap
(card 1.0), `rhythm.accent_alignment` with all notes on the beat (card 0.5) and `arrangement.role_separation` with one pitched track
(card 1.0). The registry at origin/main states this change for all three (version 2, MG-3527). Three blind spots in rev12
section 8.2 (a line with no leaps scores the maximum; a single track scores 1.0; all notes on the beat, as with eighths in 6/8,
give 0.5) therefore describe the older build only. No verdict in section 6 depends on this.

## 7. Verdict (filled 2026-12-22, RP-313)

Counts: holds on this case 18 / falsified on this case 1 (C13) / undefined 0 (of 19). None moved the wrong way. Holds and agrees
with the hand count: 18. The falsified row also agrees with its hand count (0 and 0). C13x is outside these counts. Repeat identity is
open for all rows. Each falsified metric is
handed to engineering with its case, values and fixture hashes (handoff). One planted case can falsify a metric on
that case; it cannot show the metric valid, and no count here is a quality claim.

## Amendments

None.

## 8. Repeat run (research lead, 2026-12-22 13:48 EST)

All 40 files were analysed a second time with the same binary and command. All returned 0. Compared field by field with the
first run, only the revision id differs (`revision` and `result.source.revision.id`, a new random id on every import). Every
metric value is identical, so "repeat identical" is yes for all 20 pairs, the revision id excepted.
