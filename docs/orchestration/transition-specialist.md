# Transition specialist (MG-213)

`include/midigenesis/orchestration/transition_specialist.h` (mg_core, Qt-free). Role id `transition_specialist`.

## Boundary analysis (`analyseTransitions`)

A boundary is every point where one section ends and the next begins. In the definitions below:

- B is the boundary tick;
- the last bar is the bar before B;
- a beat is the beat length in that bar.

Each boundary reports:

- `bar`: the first bar of the next section, 1-based;
- `energy_change`: the next section's energy minus the previous section's energy;
- pickups, fills, pause and harmonic connection, as defined in the table below;
- `crossing`: the number of notes that sound across B.

| Device | Rule |
|---|---|
| pickup | a foreground track (lead, winds or brass, using MG-211 layers) has a note starting in [B - beat, B) and a note starting in [B, B + beat) |
| fill | a rhythm track's last bar has at least 1.5 x the mean hits of the section's other bars, or contains a tom (41, 43, 45, 47, 48 or 50) |
| silence | a general pause: an interval of at least one beat inside the last bar in which no note of any track sounds |
| harmonic connection | `dominant` when the earlier chord's root is a fifth above the later one's. Otherwise `common_tone` when the chords share a pitch class, and `none` when they do not. `unknown` when a chord is missing |

The analysis also reports these findings:

| Code | Severity | Rule |
|---|---|---|
| `tr.abrupt` | warning | the energy changes by at least 0.3 with no pickup, fill or pause |
| `tr.harmonic_gap` | info | the harmonic connection is `none` |
| `tr.hanging_note` | warning | a note sounds across B on a track that does not play in the next section |
| `tr.out_of_range` | warning | in the zone [B - bar, B + bar): a pitched note outside the plan REGISTER (or, without one, the MG-211 instrument range), or a rhythm key outside 35..81. Anywhere in the score: a note that ends after the end of the score |

Findings are linked to the next section's first bar. A score with fewer than two sections returns
`orch.tr.no_boundaries`.

## Window bridges (`proposeTransitions`)

A request names:

- the section after the boundary (`into`);
- a track;
- optionally, a device;
- a candidate count (1..8);
- optionally, a list of strategies.

Each device maps to one catalog strategy:

| Device | Catalog strategy |
|---|---|
| pickup | `tr_motif_pickup` |
| fill | `tr_drum_fill` |
| harmonic | `tr_pivot_bridge` |
| silence | `tr_dropout` |
| thinning | `tr_rhythmic_thinning` |
| sweep | `tr_register_sweep` |
| ramp | `tr_energy_ramp` |

Without a device, the specialist tries every registered `transition` strategy that supports the track's role. They
are tried in catalog order, rotated by the seed.

Each attempt is one MGL transaction with three steps:

1. `adjust_track` sets the engine to the strategy.
2. `regenerate_phrase` regenerates only the window, which is the last bar before the boundary (the catalog default
   window of one bar).
3. `adjust_track` restores the planned engine.

The rest of the part, the other tracks and the plan's engine are unchanged. Each attempt is dry-run on a private
copy with the MG-202 lock invariant. An attempt is kept only when all of these hold:

- every window note starts in the window, ends by the boundary, lies within the track's range or GM keys and has a
  velocity in 1..127. This means zero out-of-range events.
- no note outside the window changed.
- where the device has a detector, the device is confirmed:
  - fill and pickup: the detectors above, applied to the track;
  - silence: the track itself is silent for at least one beat in the window. This is a dropout; a general pause would
    need every track to stop.
  - harmonic: the last window note belongs to the arrival chord.

  Thinning, sweep and ramp have no detector.
- it is at least 0.1 away (Jaccard over (tick, pitch)) from the current window and from every kept candidate.

Ranking: score = 0.5 x fit + 0.5 x confirmation. In both terms, d is the energy change across the boundary:

- **fit** is 0.5 + d for fill, pickup, sweep and ramp; 0.5 - d for silence and thinning; and 0.5 for harmonic. It is
  clamped to 0..1.
- **confirmation** is 1 when a detector confirmed the device and 0.5 when the device has no detector.

Candidates also report the registry metrics `longform.transition_smoothness` and `form.boundary_novelty` when they are
known. They are descriptive only.

## Errors, locks, proposals and provider

Requests are refused in these cases:

| Situation | Error |
|---|---|
| the first section as the target | `orch.tr.bad_request` |
| an unknown section, track, device or strategy | `orch.tr.bad_request` |
| a device that does not suit the track's role | `orch.tr.bad_request` |
| a section override that sets the track's engine before the boundary | `orch.tr.bad_request` |
| a locked track, or a locked section that holds the window | `orch.tr.locked` |

Locked notes in the window are kept. `transitionProposal` returns an MG-202 transaction request authored by
`transition_specialist`. An enabled provider may add a short commentary over the symbolic findings (MG-203 policy).
Mock providers are labelled.

## Sources and limitations

- S017 (Caplin, formal functions): boundary and transition functions.
- S060 (McAdams, Goodchild and Soden), which the catalog transition strategies already cite: boundary grouping.

The detectors and thresholds are original symbolic defaults. The window is fixed at one bar, because a transaction
cannot set strategy parameters. No fills, patterns or songs are copied.
