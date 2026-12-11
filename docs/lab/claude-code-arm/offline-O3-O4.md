# Offline checks O3 and O4 (measurements only, 2026-12-11)

No provider calls, no product changes. Outputs: `out/offline-checks/O3/` (band_counts.txt, whole_vs_track.txt, split.py)
and `out/offline-checks/O4/` (o4_tables.txt, o4.py). Binaries: `MidiGenesis-tmp/c1-bin-69bdf1c16`, commit 69bdf1c16.
The first O3 pass used the Dec 8 dev copy (bin-release-copy-20261211). The rerun on 69bdf1c16 gave the same values.
Run logs: MidiGenesis-out at 25b624862.

## O3: single-role tracks judged against whole-arrangement bands (dd-s36/s38/s43)

Method: (1) for every valid candidate in `docs/lab/cycles/c0*/report.json`, count values below, inside and above each
target band. (2) Generate `pop` and `house` seed 7, split each MIDI file into single-track files (tempo track kept)
and run `midigenesis analyze --all` on the whole song and on each track. Sources: the bands are built from 12 synthetic
whole compositions per style with 3-4 tracks each (`src/analysis/calibration.cpp:72,101,130,204`). The lab context is
"one track of the candidate's role" (`c01_lead_pop_bands/report.md:8`). Bands: `c01.../report.md:15`,
`c02.../report.md:16`, `c03.../report.md:16`.

| Cycle (n) | Metric | Band | Observed | In / below / above |
|---|---|---|---|---|
| c01 lead (63) | pitch.range_semitones | 0.763-0.943 | 0.050-0.517 | **0 / 63 / 0** |
| c01 | interval.leap_ratio | 0.031-0.123 | 0.000-0.792 | 7 / 11 / 45 |
| c02 bass (26) | interval.mean_abs | 0.215-0.324 | 0.000-0.892 | 9 / 5 / 12 |
| c02 | harmony.chord_tone_ratio | 0.855-0.895 | 0.500-1.000 | **0 / 8 / 18** |
| c03 drums (40) | rhythm.syncopation | 0.393-0.450 | 0.213-0.500 | 7 / 25 / 8 |
| c03 | rhythm.onset_entropy | 0.976-1.000 | 0.680-1.000 | **2 / 38 / 0** |
| c06/c07/c08 (single band) | leap / mean_abs / syncopation | same bands | - | 4/63, 9/26, 10/40 inside: successful |

Whole song vs one track (whole_vs_track.txt). pitch.range_semitones: pop whole 0.750 vs lead 0.233 (bass 0.317,
piano 0.350); house whole 0.633 vs the best track 0.433. rhythm.onset_entropy: pop whole 0.926, drums 0.929, the other
tracks 0.000-0.750. interval.leap_ratio and interval.mean_abs on the whole song equal the lead (or top) track's value,
so those metrics are already scoped to one line. Range is the pitch span of all tracks
(`pop_whole.analyze.txt:527`, "pitch span 45 semitones (36..81)"). harmony.chord_tone_ratio is unknown when the input is
a MIDI file (no chord map), so the bass check rests on the lab values only.

Why: range and onset entropy are whole-texture metrics. One line cannot span the bass-to-lead register (all 63 lead
candidates are below the band), and one non-drum part has fewer onset positions. The chord-tone band is narrow
(0.855-0.895) and comes from mixed textures. Bass candidates land at 1.0 (root idioms) or at 0.75 or below, never in between.
The line-scoped metrics (leap, mean interval, syncopation) do land inside in some cases, and the single-band cycles c06-c08 succeed.

Verdict: **supported, narrowed.** c01-c03 fail by construction: each has one whole-texture metric that a single-role
candidate cannot reach (range 0/63, chord-tone ratio 0/26, onset entropy 2/40). The claim does not extend to the
line-scoped metrics. Fix: per-role bands, or score the candidate inside the full catalog arrangement.

## O4: plan-limit failures by brief style (R-IDEA-44256)

Method: a cell is a plan-limit failure when its run line or result.json has `plan provider_failed`. In the M lane these
are 1-call stops at about 0.184 USD (`midi/M1c-3-run.log:3`). In O they are failure_code response.truncated (7) or
provider.max_tokens (8). Table by brief. Statistic: chi-square of homogeneity with a permutation p (20000 shuffles,
since the cells are small). Exact Fisher p for the 2x2 tables. Sources: `midi/M0..M4-run.log` (8192 limit),
`midi/M6a-run.log:1`, `midi/M6b-run.log:1` (plan16k), `midi/T2-run.log`, `midi/O/p*/result.json`,
`midi/O-ext/p*/result.json`. Closeout: `exploratory-closeouts.md:306,422`. Earlier claim: `steer13/s2-midi-lane.md:72-79`.

| Brief | M lane 8192 failures / attempts | Lane O failures / attempts (O + O-min) |
|---|---|---|
| funk-1 | 7/7 | 4/4 |
| gospel-1 | 7/7 | 4/4 |
| waltz-1 | 5/7 | 1/4 |
| cinematic-1 | 4/7 | 2/4 |
| dnb-1 | 3/7 | 2/4 |
| chiptune, folk, jazz, latin, rnb, techno (-1) | 1/7 each | rnb-1 1/4, the other five 0/4 |
| trap-1 | 0/7 | 1/4 |
| 8 others (ambient, house, idm, lofi, pop, reggae, rock, synthwave) | 0 (lofi, pop 0/5) | 0/4 each |
| Total | 32/136; top 5 briefs 26/32; chi2 80.4, df 19, perm p < 0.0001 | 15/80; top 5 13/15; chi2 52.1, perm p < 0.0001 |

- Replication: in lane O the five M-lane top briefs failed 13/20 and the others 2/60 (Fisher p 2e-8).
- O-ext has 75 new briefs, each run once per arm. Per-brief agreement between arms, O fail vs O-min fail:
  [[38 both ok, 6], [11, 20 both failed]], Fisher p 7e-6.
- Counter-cases: plan16k (M6a/M6b, s8 of all 20 briefs) had 0/20 failures, funk-1 and gospel-1 included.
- T2 (reserve build 8555d5e46, briefs lofi/pop/house only): 23/46 1-call plan stops spread evenly by brief
  (perm p 0.82), role-token setting (p 0.77) and turn setting (p 1.0). This is a different failure pattern, and the
  run lines do not name its code.

Verdict: **supported.** At the 8192 plan limit, failures concentrate on a few briefs (funk, gospel, waltz, cinematic,
dnb). This repeats in an independent lane, and across arms on 75 new briefs. Repeated seeds do not rescue these briefs.
A 16000 plan limit removed the failures in one seed each. That supports a per-brief plan budget or a stop rule after k
identical failures. A compactness fix is not tested here.

Limits: exploratory lanes, not evidence; effort was high throughout, so effort is not separated as a co-factor;
O reuses the M briefs (independent runs, not independent briefs); O-ext styles were not extracted (no prompt text read),
so only brief-level clustering is shown there; plan16k is n=1 per brief; T2's cause is unknown; O3 uses two generated
songs and the chord-tone ratio cannot be measured from MIDI input.
