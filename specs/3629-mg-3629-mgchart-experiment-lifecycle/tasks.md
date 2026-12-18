# MG-3629 tasks

- [x] T001 Define the declared plan, step graph, step receipt and run record in the Qt-free core beside the MG-3605 chart writer (src/core), with the optional target-card block (MG-3626) and mg.experiment/1 unchanged.
- [x] T002 [US1] Implement plan, run and status in the core controller and route `runExperiment` in src/cli/main.cpp and the MCP `chart.experiment` tool (src/mcp) to it.
- [x] T003 [US1] Refuse velocity cells without a passing MG-3627 guard and hand candidates to MG-3628 acceptance without moving a pointer; test in `core.experiment_controller`.
- [x] T004 [US2] Implement cancel and idempotent resume from receipts with credit keyed by title, plan and step; crash drill at every step boundary in `core.experiment_controller` and `cli.experiment_lifecycle`.
- [x] T005 [US3] Read title memory (MG-3609) before planning and apply 9A rotation; the five 9A fixtures in `core.experiment_rotation_9a`.
- [x] T006 [US4] Schedule within declared worker, memory and wall-clock limits, drain and restore the last good pointer; serial vs 4-worker byte equality and overload restore in `core.experiment_limits`.
- T007 moved to F11 (MG-3618 is passed; the thinning takes a rule-8 follow-up id from the lead), see amendments/003.md. As written: [P] Reduce scripts/experiment.py and scripts/morph_stdio.py to thin steps under scripts/experiments, keeping the packaged entry-point names (decision 109, no Python left at the old paths); `mcp.chart_experiment_lifecycle` over stdio.
- [x] T008 Keep `core.experiment_contract`, `cli.chart_write`, `cli.chart_midi_analysis` and governance.qt_free_core green; update docs/cli/README.md and docs/mcp/README.md.

Notes (2026-12-16): T002 partial: plan, run, status, cancel, inspect, credit and report ship as `midigenesis lifecycle` over supplied observations (`cli.experiment_lifecycle`); routing `runExperiment` and the MCP `chart.experiment` through the controller is left to the CLI and MCP parity work (F25). T003 partial: candidates go to MG-3628 acceptance (mg.accept.verdict/1, rules_stamp) without moving a pointer; the velocity-cell refusal needs the MG-3627 guard's record and is open. T006: the worker cap is two (MG-3630 admission), not four. T007 (Python thin steps) is open, left to the Python-to-C++ work (F11). T008 is checked by the gate.

Tick review 2026-12-18 (amendments/002.md): T002, T003 and T008 are met and ticked. T007 stays open (the scripts
were moved to scripts/experiments/review, not thinned; F11).

Lead decision 2026-12-18 (amendments/003.md): T007 is moved to F11; no item of this list is open.
