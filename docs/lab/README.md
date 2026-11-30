# Generator discovery lab (MG-255)

The discovery lab asks, in a reproducible and bounded way, which registered strategy, parameter values and seed
produce note material whose measured properties fall inside stated bands. It is a research notebook for the
generator catalog, not a quality oracle: every number is a measurement of generated note data against a band
chosen in advance, and no listening is performed or implied.

API: `midigenesis/generators/discovery_lab.h` (Qt-free `mg_core`). Tool: `lab_tool` (Qt-free).

## A research cycle

1. **Brief** (`cycles/<id>/brief.json`, schema `midigenesis.lab.brief` v1): question, hypothesis, author, target
   bands (explicit `{metric, low, high}` on the normalized 0..1 scale, or `{calibratedStyle, metrics}` taken from
   the MG-273 calibration of the project's synthetic reference pieces), a search space (explicit strategy ids
   and/or `category`, `role`, `maxStrategies`, `samples`, `seeds`), a sampling `seed`, `bars` and a `budget`.
2. **Candidate batch**: strategies sorted by id; per strategy, parameter sample 0 is the declared defaults and
   samples 1..k-1 are drawn uniformly inside the declared ranges from a stream named by brief, strategy and sample
   (integers when the range and default are integral; strategies without parameters use the defaults only); every
   sample is run with every listed seed, in that order, until the budget is reached. Candidates are data
   (strategy, parameters, seed) only.
3. **Checks**: typed refusal recorded as `refused`; notes must have positive durations, pitches 0..127,
   velocities 1..127 and lie inside the span (`invalid` otherwise); a second run must be identical (`unstable`
   otherwise); provenance must be complete.
4. **Measurement and ranking**: each valid candidate becomes a single-track composition in the catalog fixture
   context (D minor, 128 BPM, 4/4, i-VI-III-VII) and is measured with the registered symbolic metrics. Bands become
   MG-274 `target` objectives; candidates are ranked by Pareto fronts with unknown values incomparable (never 0).
5. **Shortlist**: rank order, skipping any candidate within the MG-253 near-duplicate distance (0.20) of one already
   chosen, at most 5.
6. **Report** (`report.json`, `report.md`): everything above with provenance and fingerprints. A cycle is
   **successful** when at least one valid candidate lies inside every band; otherwise it is reported as not
   successful.
7. **Review** (`review.json`, schema `midigenesis.lab.review`): a reviewer statement and one decision per named
   candidate (`promote` or `reject`) with a note. The committed reviews were written by the implementing agent
   during an autonomous run and say so; they are not owner approvals.
8. **Promotion** (`promoted.json`, schema `midigenesis.lab.promoted`): only promote decisions on shortlisted,
   in-band, valid candidates of successful cycles. Promoted presets are data in this folder; nothing in the product
   reads them implicitly, and the catalog, registry, defaults, fixtures and round-1 baseline never change.

## Isolation and safety

- The lab never loads or runs code, launches processes or contacts a model or the network.
- Briefs, reviews and promoted collections have closed key sets; unknown keys are refused (`lab.unknown_key`) and
  keys named `code`, `script`, `command`, `exec`, `shell`, `plugin`, `url` or `endpoint` are refused anywhere in a
  document (`lab.code_field`).
- Bounds: budget 1..256 evaluations, at most 32 strategies, 8 seeds, 8 parameter samples, 6 targets, 1..16 bars.
- "Claude-assisted" research is recorded only as the brief's `author`. A brief drafted with help from a model is
  still checked like any other data; the lab itself stays offline.

## Commands

```
lab_tool run docs/lab/cycles/<id>/brief.json [--out-dir DIR]   # writes report.json and report.md
lab_tool promote .                                              # rebuilds docs/lab/promoted.json from reviews
lab_tool check .                                                # CTest catalog.discovery_lab
lab_tool selftest                                               # CTest catalog.discovery_lab_negative
```

`check` reruns every committed brief, requires `report.json` and `report.md` to match byte for byte, recomputes the
promotions from the reviews and compares them with `promoted.json`, reproduces every promoted preset's fingerprint,
confirms the catalog fixtures of promoted strategies are unchanged and requires at least five successful cycles.

## Committed cycles

| Cycle | Question (short) | Result | Promoted |
|---|---|---|---|
| `c01_lead_pop_bands` | melody lead lines in the pop_rock range and leap-ratio bands | not successful: single-line range below the whole-arrangement band | - |
| `c02_bass_common_practice` | bass lines in the common_practice interval and chord-tone bands | not successful: chord-tone ratio of a bass line alone is 1.0 or about 0.75 | - |
| `c03_drums_electronic` | drum patterns in the electronic syncopation and onset-entropy bands | not successful: no pattern met both bands | - |
| `c04_sequence_stepwise` | stepwise integer-sequence lead lines (explicit bands) | successful | `c04_sequence_stepwise-012` |
| `c05_arpeggio_register` | chord-tone-led compact arpeggios (explicit bands) | successful | `c05_arpeggio_register-000` |
| `c06_lead_leap_band` | follow-up to c01: leap-ratio band alone | successful | `c06_lead_leap_band-022` |
| `c07_bass_interval_band` | follow-up to c02: mean-interval band alone | successful | `c07_bass_interval_band-006` |
| `c08_drums_syncopation_band` | follow-up to c03: syncopation band alone | successful | `c08_drums_syncopation_band-012` |

The unsuccessful cycles are kept on purpose: they record that bands calibrated on whole multi-track arrangements
(MG-273) do not transfer to a single track for range, chord-tone ratio and onset entropy. The follow-up cycles test
the decomposed hypotheses with bands that are properties of a single line.

## Sources

Method lineage only (register): S043 and S051 (generate-and-test loops in algorithmic composition), S044
(functional taxonomy of generation systems), S063 (report what a system does for creators instead of proxy quality
claims); ranking reuses MG-274 (S111), diversity reuses MG-253 (S032). No new sources, no copied music.
