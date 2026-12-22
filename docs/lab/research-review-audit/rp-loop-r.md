# Group r: metric reliability, baselines, oracle defects and coordination

2026-12-22 (EST). Code read at origin/main 39b9708eaf. No program, build or test was run; "met" means the test was read.
One row per item is in `rp-loop-r.tsv`: 3 met, 2 covered, 2 duplicate, 1 needs-run, 3 needs-engineering, 2 not-worth-it.
RP-360 is computed from recorded files: `rp360-seed-reliability.tsv`.

## Shared question: can a metric value be trusted as it is shown?

- **Repeatable: yes, with exceptions.** On 24 fixed plans with 20 seeds each, 119 of 124 metrics have a defined
  reliability (share of the spread that comes from the song, not the seed). One is below 0.5 (`expression.velocity_arc`,
  0.486), one more below 0.75 (`development.transformation_diversity`, 0.695), six in all below 0.9. Five cannot be judged:
  four never vary and one was never known. For 21 of the 119 the seed changes nothing at all.
- **Limits.** The plans are fixed text, so only the generated parts vary. A repeatable metric is not thereby a valid one.
- **Readable: no.** The card a reader sees does not name a baseline, a known way to game the metric, or limits we proved.

## Real gaps

1. **Metric cards hide known gaming.** `melody.leap_recovery` is shown as "checked" (`src/analysis/metric_registry.cpp:245-247`),
   while `src/analysis/range_profile.cpp:300-312` shuts it out as a "known gameable metric". The recorded study
   (`tests/regression/benchmarks/validity-study.json`) flags it and `rhythm.accent_alignment` as gameable, and
   `melody.phrase_development` and `interval.gap_fill` as inflatable. No card says so. Task E1.
2. **`rhythm.meter_coherence` cannot see 6/8.** It takes the eighth as the beat in 6/8, so a steady stream of eighths
   scores 1.0 (`src/analysis/analysis.cpp:280, 419-422`; case MC-2 in `rev12-construct-checks.md`). Its card says "none
   recorded". MG-2078 AC-3 (pending) takes the beat from each bar, which does not change this. Task E1 states the limit.
3. **A cadence goal on chord symbols is skipped without a message** (`src/mgl/harmony.cpp:245`): the check runs only when
   both chords are roman numerals. MG-2036 AC-1 (pending) covers it.

"Resistant" in the recorded gaming study needs care: for `harmony.cadence_coverage`, `longform.final_resolution` and
`longform.energy_arc_fit` the search gained exactly 0.0, so it never moved them. That is not proof of resistance.

## Engineering tasks

- **E1 (RP-361, RP-364; one change with T3 of `rp-loop-b.md`).** In `MetricCard`
  (`include/midigenesis/analysis/metric_registry.h:59-66`) add `gaming` (gameable, inflatable, not moved, resistant or
  untested, with its source) and `listener_evidence` ("untested" for every metric today). Fill the first from the
  recorded study. Copy the limits proved in `rev12-construct-checks.md` into `failureModes`, starting with
  `rhythm.meter_coherence` in 6/8. Print the fields in `src/analysis/metric_cards.cpp:267-277` and wherever else a card is
  shown. Let `range_profile.cpp:300` read its list from the cards; `stepwise_ratio` and `role_separation` are on that
  list without a row in the study, so they need a source or "untested". Acceptance: every registered metric has both
  fields, and each study flag equals its card. Planted failure: the `leap_recovery` card without its flag fails the test.
  Values do not change, so no `@2` metric is needed.
- **E2 (RP-672, low priority).** `tests/oracles/theory/main.cpp:7` can plant four faults: interval, rotation, voice order,
  cadence order. The protocol also lists hand-made ones: no octave-shift exception, no step exemption, no inner-voice
  exception, an open window end. Add a plant for each and one row each in `contract/cases.txt`. Acceptance: every row
  fails `compare`. Planted failure: a plant that changes nothing is reported as "not caught".

## Run protocol (offline, 0 USD, one named binary with its sha256)

- **R1 (RP-357), added to P1 of `rp-loop-c.md`.** Question: do accepted repairs cost novelty or section contrast?
  Input: the 24 workspaces of P1, arm `located-repair`, seed base 1000. Before the repair and after it, run
  `midigenesis_ws export DIR --branch B --format mgproj --out F.mgproj` (B = `main`, then `auto/revise-1`), then
  `midigenesis_ws studio analyze --all --input F.mgproj --json` (96 commands). Use `.mgproj`, not MIDI, so the sections are
  kept. Read `development.novelty_ratio` and `arrangement.section_contrast`. Use only songs with an accepted repair and
  both values known; list the rest. Rule, fixed now: "repairs lower it" only if an exact two-sided sign test gives
  p < 0.025 for that measure (two measures), ties left out. With fewer than 7 changed songs report "not estimable". Void if a second
  analysis of one file differs. P1 only repairs eight bars, so this says nothing about whole-song revision.
- **Extra readouts for P5 of `rp-loop-b.md` (RP-359), no extra calls.** (a) Order stability: for each ranker, the share of
  candidate pairs that keep their order when seeds 1-100 are ranked alone and with seeds 101-200. (b) For pools of 25,
  50, 100 and 200 seeds: best composite value and mean distance to the nearest neighbour. Description only, no pass value.

## Finding by finding

**RP-364.** Key profile: three libraries agree on all 48 values (`r8-key-profile-sources.md`), the first printed table was
not read, and that is stated (MG-1049). Accent alignment: v2 follows the bar grouping. Planned energy is lost in
plain MIDI but kept with plan marks; the false 0.5 is MG-1105 (pending). Estimator error: `rp-loop-b.md` T3. The
copied-neighbour continuity measures were never built. Comparing engines is a study idea, not a defect. Cadence
strength and final resolution read the local key (MG-2063); the cadence class is MG-2043 (pending). Difference by musical
dimension: MG-2755 (pending).

**RP-428, proposed no-ask rulings.** (1) The pipeline limit of 64 bars (`include/midigenesis/generators/pipeline.h:35`) and
its refusal to overwrite the project are deliberate. (2) The E32 routes belonged to an experiment that has ended. (3) A
consented model repairing plan faults inside the unattended loop has no id, nearest MG-2712 and MG-2654; ask only after
RP-629 shows that located repair helps.

## Papers

No wrong statement found in the E09, E11 and E64 rows I compared. The E11 row (`manuscript.md:1080`) already separates the
pass value from the first pick.

## Not checked

- Ledger words searched: card, gaming, gameable, goodhart, exploit, inflatable, known limit, listener, preference,
  baseline, shuffle, novelty, section contrast, meter coherence, mutation, sysex, import warnings, P010. "No id" rests on these.
- Whether the named tests pass today, and the run time of R1. Main has moved since 39b9708eaf; the newer commits were not read.
- Whether every card is shown outside `studio metrics card`. E43 and E63 stay sealed and were not used.
- For RP-689, that a role task lists only its own tools (`core.role_tools` exists; I did not read its cases).
