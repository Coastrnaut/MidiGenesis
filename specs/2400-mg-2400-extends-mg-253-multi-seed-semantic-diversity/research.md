# Research: MG-2400

- R1 Voice rule. Decision: nearest-pitch streaming within 7 semitones. Rationale: simple, deterministic, separates interleaved registers; the 7-semitone bound keeps a melody's leaps of up to a fifth in one voice. Alternative: MG-687 pitch-rank lines (rejected: rank lines follow the top pitch, which is the event stream again when lines alternate).
- R2 Keep the existing switch. Decision: new `disable(id, reason)` beside `setEnabled`. Rationale: `setEnabled(..., false)` is used by tests/core_standalone/pipeline_check.cpp:373, recipes_check.cpp:113, strategy_browser_check.cpp:145, tests/unit/test_catalog.cpp:97 and test_math.cpp:55.
- R3 CHART: the generator catalogue descriptor is not a CHART input; no research ruling needed.
