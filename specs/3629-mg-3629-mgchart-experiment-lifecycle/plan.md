# MG-3629 plan

Technical context: C++20, Qt-free core, offline CTest fixtures. Today the `experiment` command (src/cli/main.cpp `runExperiment`) hands the scheduling to scripts/experiment.py and scripts/morph_stdio.py from MG-3605, packaged by the optional `mg_offline_experiment` target (src/CMakeLists.txt).

Move the lifecycle into one Qt-free controller in the core beside the MG-3605 chart writer: a declared plan, a step graph, per-step receipts and one run record per workspace. Plan, status, cancel and resume are operations on that record. The CLI and the MCP `chart.experiment` tool call the same controller. Under decision 109 the Python that remains becomes thin experiment steps under scripts/experiments; the packaged entry-point names stay, and MG-3618 (F11) moves the rest.

Resume reads the receipts: a step with a valid receipt is reused, a step without one runs again, and credit is written once with a key of title, plan and step. Parallel workers take steps in a fixed order and results are merged in declared order, so serial and parallel records are byte-identical. The scheduler reads declared worker, memory and wall-clock limits; on overload or crash it drains workers and restores the last good pointer from the run record.

The target card (MG-3626) is an optional block of the request; without it mg.experiment/1 behaves as before. Title memory (MG-3609) is read before planning to apply 9A. The audibility guard (MG-3627) is checked before any velocity cell is used. Candidates go to MG-3628 acceptance; the controller never moves a pointer itself.

Constitution check: Principle II (offline, deterministic core) holds: no network, no DAW, no resend. Principle V: proportionate tests. Qt-free core guarded by governance.qt_free_core. No CLAUDE.md change. Pass.

Tests (offline fixtures, tests/cli and tests/core): `core.experiment_controller` (serial vs 4-worker records, crash drill at each step boundary, refusals), `cli.experiment_lifecycle` (plan, status, cancel, resume), `mcp.chart_experiment_lifecycle` (same through stdio), `core.experiment_rotation_9a` (the five 9A fixtures), `core.experiment_limits` (worker cap and overload restore). Existing `core.experiment_contract`, `cli.chart_write` and `cli.chart_midi_analysis` must stay green.
