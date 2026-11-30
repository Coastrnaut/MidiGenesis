# Research: MG-190 Rhythm tools

## D1 Passage guard and preservation record
- **Decision**: every read-only result carries `passage` {`meter`, `start_tick`, `end_tick`, `bars`, `ticks_per_bar`} and
  `preservation` {`meter_unchanged`, `span_ticks`, `notes_in`, `notes_out`, `dropped`, `shortened`, `added`,
  `max_onset_shift`, `bar_changes`}; generator output is passed through one guard (drop notes starting outside [t0, t1),
  shorten notes ending after t1).
- **Rationale**: the acceptance "meter and duration preserved" becomes a machine-checkable record and the guard keeps the tool
  contract even if a reused generator emits past its nominal span; nothing is hidden.
- **Alternatives**: refusing any spill (rejected: a fill's last hit would fail a whole request); trusting generators (rejected: no
  independent guarantee).

## D2 Groove: templates and feels
- **Decision**: `template` uses `gen::applyGroove` (bar-bounded by construction); `feel` uses the MG-232 feel transformations, which
  keep pitch and duration and clamp into the span but may cross a bar line — counted in `bar_changes`. Exactly one is required.
- **Rationale**: both exist and are tested; reporting rather than forbidding bar crossings keeps the feel library unchanged.

## D3 Accent patterns (velocity only)
- **Decision**: positions are measured from the bar start in the bar's beat unit. `metric`: downbeat strong, other beat starts
  medium, everything else weak. `backbeat`: beats 2 and 4 (index 1 and 3; in bars of other lengths every odd beat) strong,
  other beat starts medium, rest weak. `euclidean`: the bar is split into `steps` equal steps (bar ticks must divide, else
  `mcp.rhythm.grid`); notes on an accented step of `gen::euclidean(pulses, steps, rotation)` strong, other step starts medium, rest
  weak. New velocity = round(v + amount × (target − v)) clamped 1..127. Defaults strong 112, medium 92, weak 68 (MG-231 accent
  levels).
- **Rationale**: metric hierarchy (S019) and euclidean pulse placement (S021) are documented concepts already in the code.

## D4 Polyrhythm layout
- **Decision**: cycle = `cycle_bars` bars; `gen::polyrhythm(ratios, cycle)` gives exact onsets; repeated for every cycle of the
  passage; note duration = max(1, floor(gate × cycle / r)); default pitches 36, 42, 38, 46 (kick, closed hat, snare, open hat);
  velocity 100 on the cycle start, 80 otherwise.

## D5 Fill
- **Decision**: `gen::generateTransition` kind `fill` with boundary = end of the passage and `window_beats`; velocities clamped to
  1..127 (the library ramps them); window must lie inside the passage.

## D6 Region regeneration
- **Decision**: same transaction as `generator.apply` (`adjust_track {engine}` + `regenerate_phrase {seed}`), but `strategy` is an
  enum of live-catalog strategies serving Drums or Percussion; section overrides selecting another engine are refused like
  `generator.apply`. After the candidate is created the tool compares plan meters, sections and the compiled meters and total
  bars against the base; a mismatch discards the candidate (`mcp.rhythm.meter_changed`).
