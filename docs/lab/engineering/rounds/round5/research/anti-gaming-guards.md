# Anti-gaming melody guards (MG-622)

Design note for the melody guards that `evolve.search`, `evolve.rank` and `evolve.refine` apply by default
(guard table `mg.melody_guards.v1`, `include/midigenesis/evolution/melody_guards.h`). It records each band, where its
value comes from and its limits. The table below is checked against the core table by CTest `core.melody_guards`.

**These are guards on symbolic metrics, not judgements of musical quality.** No listening, user research or
calibration study was done for this feature. The bands are heuristic: they come from the research lead's lab
measurements and the metric registry's typical bands, and they stay heuristic until a calibration on a corpus exists.

## Why guards

- Engine cookbook sweep (`docs/lab/engine-cookbook.md`, finding 1): ranked "more is better", the top leads were
  L-system and cellular-automaton engines (`lsys_dragon_turns`): motif recurrence 0.96 and stepwise 0.95, but interval
  entropy 0.31 and half the range.
- MCP trial (`docs/lab/mcp-trial.md`, lofi_rain_study): the `evolve.search` winner i22 (`contour_flat`) read "in band"
  on every objective while section B2 had become an A4/G4 oscillation with 25 instead of 55 notes; the song-wide
  metrics diluted the damaged section, and the song still failed the hard gate. Proposal P9: optional gate pass and
  default guard objectives.
- Research proposal EP-5 (`docs/lab/engineering-plan.md`): calibrated melody target bands (stepwise about 0.6-0.75,
  interval entropy at least 0.5, range) as default guard objectives and an optional gate-pass requirement.
- Register row: `docs/lab/engineering/rounds/round5/research/song-craft-register.md` (MG-622): S1108 (corpus percentiles are descriptive),
  S032 and S033 (symbolic metrics have limited perceptual meaning), plus the two lab documents above.

## Guard bands

Measured on the regenerated region of each melodic gene (track roles Lead, Winds, Brass; notes starting inside the
section or bar range, highest note per onset) in `evolve.search`, and on the song's melody line (the metric values)
in `evolve.rank` and `evolve.refine`. A region with fewer than 8 intervals has unknown measures: no entropy, stepwise
or range finding fires there.

| band | measure | limit | bound | level | scopes | source |
|---|---|---|---|---|---|---|
| `interval_entropy_floor` | interval_entropy | floor | 0.5 | reject | region, song | EP-5 (interval entropy at least 0.5); cookbook finding 1 (gamed leads at 0.31); mcp-trial i22 |
| `range_ceiling` | range_semitones | ceiling | 36 | reject | region | mcp-trial (pop BRIDGE swept 60 semitones in one bar); register limits shape melodic motion (S120, bibliographic record only); three octaves is a default, not a measured value |
| `stepwise_ceiling` | stepwise_ratio | ceiling | 0.75 | alarm | region, song | EP-5 (stepwise about 0.6-0.75); the MG-622 acceptance makes the 0.75 ceiling a soft alarm; cookbook finding 1 (gamed leads at 0.95) |
| `range_alarm` | range_semitones | ceiling | 24 | alarm | region, song | EP-6 (leads stay within two octaves); at song scope `melody.range_usage` = range / 24 reaches 1.0 |
| `note_count_floor` | note_count_ratio | floor | 0.5 | alarm | region | mcp-trial P9 (note-count floor per regenerated section); i22 kept 25 of 55 notes |

Reject: `evolve.search` rejects the individual (code `evolve.guard.<measure>`); `evolve.rank` lists the version after
every eligible one (`eligible: false`); `evolve.refine` refuses states that add a reject finding the start did not
have. Alarm: reported (`evolve.guard_alarm.<band>`), never a rejection.

## Guard objectives

Added to the caller's objectives (weight 1 each, target sense) by all three tools when guards are on. When the caller
already states an objective on the same metric, the caller's objective is kept and that guard objective is skipped
(the ranking accepts each metric once); the bands above still apply to the metric.

| metric | low | high | source |
|---|---|---|---|
| `melody.interval_entropy` | 0.5 | 0.85 | EP-5; the upper bound sits between the metric registry typical band (0.4..0.8) and maximal spread |
| `melody.stepwise_ratio` | 0.6 | 0.75 | EP-5 (stepwise about 0.6-0.75) |
| `melody.range_usage` | 0.4 | 0.9 | metric registry typical band (`src/analysis/metric_registry.cpp`); cookbook finding 1 (half the range) |

## Switches

- `guards` (default true): `guards: false` restores the earlier ranking, search and refinement semantics exactly
  (checked by golden digests of the pre-feature responses); the response still carries the `guards` block, which
  says the guards are off.
- `require_gate` (default false): a search individual whose result fails the hard gate is rejected with the gate's
  first error code; every stored entry reports `gate_passed`; rank lists gate-failing versions last; refine refuses
  gate-failing states and a gate-failing start (`mcp.evolve.gate_failed`).

## Limits

- The bands are heuristic until calibrated; the gaming cases they come from are single examples (one sweep, one trial).
- Interval entropy and stepwise ratio are read on the first Lead track's melody line at song scope (as the metrics
  do today); EP-20 (whole-melody metrics) may change that line, and the song guards follow the metrics.
- Region guards apply only to melodic roles; a degenerate pad or bass line is not guarded here.
- MG-618 owns the gate's reasons; this feature reads only pass/fail and the first error code.
- Results are measured in `.autonomy/evidence/MG-622/` (sweep and lofi logs); no listening was done.
