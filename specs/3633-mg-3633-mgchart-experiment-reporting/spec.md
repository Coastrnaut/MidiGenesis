# MG-3633 · MGChart experiment reporting (F24)

Programme row F24. Owner decision 115, 2026-12-16. Reads the records of the MG-3629 controller, the MG-3631 cache and the MG-3609 title memory.

## Scenarios

1. (P1) After a block of experiments the reviewer reads one report: unique titles, strict passes, retained reasons, CPU and wall time, scratch, cache use, the first eligible result and QA time, each with its source.
2. (P1) The six 124 runs are reported as one title and 48 results with zero new strict titles, and no delivery forecast.
3. (P2) The 001 recovery is reported as 54 computed choices with one measurement exclusion, 53 comparable, and 53 cache hits counted as reuse, not as extra evaluations.
4. (P2) The same question charged twice through a new branch is flagged; a documented reopening is not.

Edge cases: a missing denominator (reported unknown); a zero rate (said, forecast withheld); a transition without evidence (listed); a correlated repeat of the same request (counted separately from distinct requests).

## Requirements

- FR-1. Partition request ids into preflight rejections, aliases and unique requests, and unique requests into completed, failed, skipped and pending (running or unresolved counts as pending). Both partitions must add up or the report is refused.
- FR-2. Report cache reuse, measurement exclusion, refusal, eligibility and strict results as overlapping attributes, never extra states.
- FR-3. Keep distinct denominators: credited MIDI, score pairs, independent causes and unique qualifying title ids; raw observations and correlated repeats are separate from distinct requests.
- FR-4. Report first-time strict titles per engineer hour and per elapsed hour, titles entering and leaving qualification, verified private selections, audio-qualified titles and installations, and the rotation, unresolved and reopened counts with their evidence.
- FR-5. A missing denominator is "unknown"; a zero rate is reported as zero; either withholds the forecast; a forecast also needs a separate QA estimate. Nothing is extrapolated from evaluations per second.
- FR-6. Flag a question charged twice (two routes for one title and question without a documented reopening).
- FR-8. Owner decision 144 (reporting only, relayed by the lead 2026-12-16): show the edit size next to every gain: notes changed per step, split by pitch, onset, length and velocity, the lanes touched, a per-chain total (one chain per workspace run) and chart points per 100 changes, with the field names of the scoring group's accept.py (`edit_size` {notes_changed, pitch, onset, length, velocity, lanes_touched}; `edit_size_total` adds chart_points, points_per_100_changes, null when nothing changed). These fields never feed admission, a ranking, a proposal or a verdict.
- FR-7. No combined score. Offline; the core stays Qt-free.

## Success criteria

- SC-1. The six 124 runs report 1 title, 48 raw results, 8 distinct requests, 0 new strict titles and a withheld forecast.
- SC-2. The 001 recovery reports 54 computed, 1 excluded, 53 comparable, 53 cache hits and 54 fresh evaluations.
- SC-3. Every report's partitions add up; a credited title counts once and not at all when it is in the starting set.
- SC-5. Rankings, proposals, states and credit verdicts are identical with and without the edit-size fields; the report differs only in its edit_size section.
- SC-4. A copied branch with its own route is flagged; a reopening by new evidence is not.

## Assumptions

Installations are never made by the controller and are reported as zero with that source. Dependencies: MG-3630, MG-3632 (records), MG-3609.
