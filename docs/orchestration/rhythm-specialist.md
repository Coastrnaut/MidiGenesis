# Rhythm specialist (MG-207)

`include/midigenesis/orchestration/rhythm_specialist.h` (mg_core, Qt-free). Role id `rhythm_specialist`.

## Metrical grid (`metricGrid`)

Every bar is analysed on its own meter's sixteenth grid (unit = PPQ / 4). Each position gets a weight:

| Weight | Position |
|---|---|
| 4 | downbeat |
| 3 | start of the middle beat group (even number of at least four groups) |
| 2 | other beat-group starts |
| 1 | remaining denominator pulses, or the half-group in x/4 and x/2 meters |
| 0 | every other sixteenth |

Beat groups:

- x/2 and x/4: one group per pulse.
- x/8 and x/16 meters whose numerator is a multiple of 3 (above 3): threes.
- Numerator 3 or less: one group.
- Other even numerators: twos.
- Odd numerators: twos followed by a final three (5/8 = 2+3, 7/8 = 2+2+3).

| Meter | Weights |
|---|---|
| 4/4 | 4 0 1 0 2 0 1 0 3 0 1 0 2 0 1 0 |
| 3/4 | 4 0 1 0 2 0 1 0 2 0 1 0 |
| 6/8 | 4 0 1 0 1 0 2 0 1 0 1 0 |
| 7/8 | 4 0 1 0 2 0 1 0 2 0 1 0 1 0 |

## Review (`reviewRhythm`)

The specialist profiles every non-empty track, bar by bar. Each profile records:

- the meter of the bar,
- the number of onsets (distinct start ticks),
- the snapped grid positions (nearest sixteenth),
- the density (onsets per denominator beat),
- the syncopation,
- the accent alignment,
- the number of onsets off the grid.

**Syncopation.** Each onset at weight w whose next stronger position q in the bar is silent adds w(q) - w. At the
end of the bar, the next bar's downbeat stands in for q. The total is divided by the number of onsets.

**Accent alignment.** The mean velocity on strong positions (weight 2 or more) minus the mean velocity on weak
positions.

**Pairs.** For every pair of non-empty tracks, the review reports their coincidence: the Jaccard similarity of their
(bar, position) onsets.

Findings (all info, each naming bar, track and section):

| Code | Meaning |
|---|---|
| `rhythm.missing_downbeat` | a drums or bass bar with onsets but none on the downbeat |
| `rhythm.accent_against_meter` | weak positions louder than strong ones by more than 10 velocity |
| `rhythm.density_jump` | neighbouring bars in a section differ in density by more than a factor 2 |
| `rhythm.off_grid` | onsets between sixteenths (triplets, microtiming) |
| `rhythm.unison` | two tracks with identical non-empty onsets in every bar of a section of at least two bars |

## Candidates (`proposeRhythms`)

A request names a track, a plan section, a candidate count (1..8) and, optionally:

- an explicit strategy list,
- a partner track to interlock with.

Strategies are registered catalog strategies of category rhythm or groove that support the track's role. Without an
explicit list, they are taken in catalog order rotated by the seed.

Each attempt pairs a strategy with a seed (round-robin, seeds ctx.seed, ctx.seed + 1, ...), with at most
4 x candidates attempts. Each attempt is dry-run on a private copy: `adjust_track` engine (when different), then
`regenerate_phrase` for the section with that seed.

An attempt is kept only when its onsets are at least 0.2 (Jaccard distance) away from both:

- the current rhythm,
- every candidate kept so far.

Scoring:

score = 0.4 x on-grid share + 0.3 x clamp(accent alignment / 40 + 0.5) + 0.3 x contrast

Contrast is 1 - partner coincidence when a partner is named, otherwise the distance to the current rhythm.

Refusals:

- Locked tracks and sections: `orch.rhythm.locked`.
- Bad input: `orch.rhythm.bad_request`.

Locked notes survive through MGL and the MG-202 lock invariant. The engine change applies to the whole track, but
only the requested section is regenerated.

`rhythmProposal(snapshot, candidate)` returns the transaction as an MG-202 request. The approved rhythm equals the
candidate's dry run.

## Provider policy

The review can add an optional commentary over the symbolic findings only, following the MG-203 policy. Mock
providers are labelled as protocol tests, and the profiles are identical with or without a provider.

## Sources

- S019 (metrical hierarchy)
- S022 (syncopation measures)
- S021 (grid and onset sets)
- S020 (syncopation in groove, as motivation only)

The weights, thresholds and ranking are original. No groove template, recording or artist pattern is used.
