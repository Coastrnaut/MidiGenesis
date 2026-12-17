# MG-3629 tasks

- [ ] T001 Define the declared plan, step graph, step receipt and run record in the Qt-free core beside the MG-3605 chart writer (src/core), with the optional target-card block (MG-3626) and mg.experiment/1 unchanged.
- [ ] T002 [US1] Implement plan, run and status in the core controller and route `runExperiment` in src/cli/main.cpp and the MCP `chart.experiment` tool (src/mcp) to it.
- [ ] T003 [US1] Refuse velocity cells without a passing MG-3627 guard and hand candidates to MG-3628 acceptance without moving a pointer; test in `core.experiment_controller`.
- [ ] T004 [US2] Implement cancel and idempotent resume from receipts with credit keyed by title, plan and step; crash drill at every step boundary in `core.experiment_controller` and `cli.experiment_lifecycle`.
- [ ] T005 [US3] Read title memory (MG-3609) before planning and apply 9A rotation; the five 9A fixtures in `core.experiment_rotation_9a`.
- [ ] T006 [US4] Schedule within declared worker, memory and wall-clock limits, drain and restore the last good pointer; serial vs 4-worker byte equality and overload restore in `core.experiment_limits`.
- [ ] T007 [P] Reduce scripts/experiment.py and scripts/morph_stdio.py to thin steps under scripts/experiments, keeping the packaged entry-point names (decision 109, no Python left at the old paths); `mcp.chart_experiment_lifecycle` over stdio.
- [ ] T008 Keep `core.experiment_contract`, `cli.chart_write`, `cli.chart_midi_analysis` and governance.qt_free_core green; update docs/cli/README.md and docs/mcp/README.md.
