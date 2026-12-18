# Research: MG-3527

## R1. Where the old fallback value goes

- **Decision**: the metric result keeps today's fallback as its stored value, with the unknown flag set and the
  detail "unknown: <reason>".
- **Rationale**:
  - Every user-facing printer already hides the value of an unknown metric:
    - the chart report prints "unknown" (chart_analysis.cpp:538);
    - the evaluation view prints null (evaluation_view.cpp:158);
    - suggest and headroom skip unknown metrics.
  - Two readers read the stored value. Version-1 diversity descriptors read `m->value` when it is finite. The
    metric-registry fixture dump prints value and unknown together. Keeping the stored value holds their bytes,
    except for the unknown flag in the dump, which is the intended change.
- **Alternatives considered**: store 0.0, as `unknownMetric` does. Rejected: it moves version-1 descriptors, and the
  goldens recorded under them, without a version change.

## R2. Chart scorer byte identity first

- **Decision**: before the engine changes, record the chart scorer's outputs at the base revision:
  - `analyze-chart` JSON;
  - `chart-score`;
  - `suggest --json` (bounds);
  - the chart headroom report.
  They are recorded on the four dev fixtures (funk-002, industrial-035 and the identity set) and on planted charts that
  hit each of the four missing-input conditions. The test then compares byte for byte.
- **Rationale**: reading the source shows the chart scorer already marks these four unknown, under conditions that
  contain the engine's:
  - accent_alignment: the same on/off-beat test over all tracks;
  - role_separation: the same "two pitched tracks with notes" test;
  - dissonance_rate: the chart condition is wider (unsupportedMetrics);
  - leap_recovery: the same >4-semitone test, applied per lane on the lane's top line.
  The chart scorer also never prints a stored value for an unknown metric. The harness turns this reading into
  proof. If it fails, the work stops and is reported (lead, 2026-12-18).

## R3. Diversity descriptor rule v2

- **Decision**: `DiversityConfig.descriptorRule` takes "v1" (the default, today's rule) or "v2".
  - Under v2, an unknown or absent descriptor axis is left out of the novelty distance for that individual: the
    distance is computed over the known axes and scaled by the number of axes.
  - Under v2, grid placement puts the individual in a dedicated unknown bin on that axis.
  - The search output records `descriptor_rule` and, per individual, the unknown axes.
- **Rationale**:
  - RP-713: a mid value (0.5) or a stored placeholder makes missing data look measured.
  - Leaving the axis out keeps novelty honest.
  - Keeping v1 as the default holds every existing golden (lead, 2026-12-18).
- **Alternatives considered**:
  - Make v2 the default now. Deferred: it is a separate decision, because it moves search results.
  - Map unknown to 0.5 in v2. Rejected: it is the RP-713 finding itself.

## R4. Scope notes at caps

- **Decision**: when a cap applies, the metric's detail gains a suffix, for example "(first 256 of 300 bars)" or
  "(first 4096 of 5000 intervals)". The value is unchanged. The caps are 256 bars (form, literature and rhythm
  pattern), 4096 intervals or samples (interval, polyphony) and 65536 beats (texture).
- **Rationale**: no number moves; only detail text changes, on songs past a cap.

## R5. What may move, and what may not

- **May move**, each with a stated reason, under the metric registry's new definitions and the migration test:
  - engine composites on sparse material;
  - metric-card and evaluation goldens that show the four metrics as unknown;
  - detail strings past caps.
- **Must not move**:
  - the chart scorer (R2);
  - version-1 diversity search goldens;
  - every Music-lane number.
- **Historical evidence** (tests/evidence/entries/*/real): these are frozen records of past runs and stay as they
  are. Historical freezes govern reproduction only at their cited revision. A test that recomputes from current code
  and compares with them, if one exists outside the `history` label, is listed and handled with a version note, not
  by editing the record.

## R6. Readers that ignore the unknown flag

- **Decision**: no change to readers that ignore the flag. These are the export package's metrics.json (package.cpp:1107,
  which prints value and unknown side by side) and the code that reads values directly (album relations, listening,
  campaigns, prompt kit, suggest_explain). R1 keeps the stored value, so they see the same numbers as today and their
  outputs do not move. The only outputs that change are those that honour the flag: composites, the evaluation
  view, the metric card and the registry dump's unknown column.
- **Rationale**: this limits the blast radius to the intended surfaces. Making package.cpp print null for every unknown
  metric would change export goldens for metrics outside this feature, so it is out of scope. It is a candidate
  follow-up under RP-713, reported to the lead.
