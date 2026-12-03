# Research: MG-636 Engine robustness per section

Sources: docs/lab/engine-cookbook.md (finding 3: 10,926 generations, 221 errors; `af_*` need >= 5 bars), docs/lab/
engineering-plan.md (EP-15, R5-G), docs/lab/songs2/NOTES.md (register refusals `groove.infeasible`,
`accompaniment.infeasible` below 24 semitones), src/mgl/lint.cpp `probeEngine` (MG-619 register probe precedent).

## R1 Where to fall back

- Decision: at the two song writers (MGL compile step 4, `composeSong` per role and section), through one shared core
  helper `gen::runWithFallback`.
- Rationale: these are the only call sites that write a whole song section by section; single-engine tools have no
  song to save and must keep reporting the engine error (spec FR-013).
- Alternatives: inside `GeneratorRegistry::run` (rejected: would change preview, pipeline, catalog fixtures and hide
  errors everywhere); pre-emptive skip below the measured minimum (rejected: engines sometimes succeed below the
  probe minimum in other contexts, so skipping would change output that compiles today).

## R2 Which fallback engine

- Decision: a fixed per-role chain of simple catalogue engines, chosen from the measurement (min bars 1, smallest
  register span among simple engines of that role, plus a second, more permissive engine); a test asserts each chain
  engine is registered, lists the role (or is used cross-role by an existing profile) and measures min bars 1.
- Rationale: deterministic, documented, reviewable; no hidden search.
- Alternatives: the preset default engine (MGL has no preset); best-scoring engine (needs analysis at compile time,
  slow and non-obvious).

## R3 Parameters and streams for the fallback

- Decision: same section, bars, register, context; only the parameters the fallback declares are passed (energy,
  density); the same seed stream is used (the registry substreams by engine id, so the output differs from the
  requested engine but is deterministic).
- Rationale: the registry rejects unknown parameters; cell params belong to the requested engine.

## R4 Measuring limits

- Decision: catalogue fixture input (D minor, 128 BPM, 4/4, i-VI-III-VII, seed 2026, default parameters, first role).
  Minimum bars: smallest n in 1..8 such that the engine succeeds for every length n..8 (start bar 0). Minimum register
  span: with 8 bars, register centred on the fixture register midpoint (low = mid - floor(s/2), high = low + s),
  smallest s in 0..fixture span such that every span s..fixture span succeeds. Reasons below each limit are recorded
  (error code).
- Rationale: monotone "works from here up" limits are what a plan author needs; centring keeps the probe inside
  the role's usual band; the fixture is the catalogue's documented context.
- Limitation: limits are for one context; search engines that depend on harmony (e.g. counterpoint, voice leading) may
  fail at other chords even above their limits (that is what the fallback covers). Spans are only probed up to the
  fixture span (an engine needing more than its fixture span would already fail its fixture, which the catalogue
  forbids).
- Alternatives: multi-seed probes (rejected for now: 4x cost, and the fixture seed is the catalogue's reference);
  reading thresholds from source code (rejected: guessed, not measured, and drifts).

## R5 Announcement surface

- Decision: MGL `mgl.compile.engine_fallback` warning at the track path; `ComposeReport::fallbacks` plus a report
  note; `midigenesis generate` prints `fallback:` lines only when there is one (unchanged stdout otherwise).
- Rationale: warnings already reach CLI, MCP, studio diagnostics and the coordinator; exit codes stay successful.

## R6 Callers that measure raw plan validity (analyze U1, task T017)

- Decision: `src/evolution/comparative_benchmark.cpp` (both MGL compile calls) sets `engineFallback = false`: the
  comparative benchmark's arms count invalid plans (MG-286 evidence records `mgl.compile.engine_failed` cells), so its
  metric keeps its historical meaning. Every other caller (CLI `mgl compile`, MCP authoring and workspace tools,
  studio editor and composer session, orchestration plan revisions and dry runs, workbench, legacy import) uses the
  default and gets the announced fallback.
- Rationale: the acceptance targets song production; measurement instruments must not change definition silently.

## R7 Fallback chains as measured (implementation)

From docs/catalog/engine-limits.md: conventional first engines measure 1 bar with a 2..12-semitone register minimum
(`contour_arch` 2, `bass_root_fifth`/`comp_block`/`pad_voice_led` 12); the last-resort engines measure 1 bar and a
1-semitone register (`chord_tone_weighted`, `tresillo_bass`, `arp_up`, `arp_down`, `drone_fifths`, drums). The check
enforces both properties.
