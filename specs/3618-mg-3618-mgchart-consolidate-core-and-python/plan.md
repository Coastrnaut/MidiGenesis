# MG-3618 plan

Technical context: C++20 Qt-free core, CMake, Python only under scripts/experiments (CLAUDE.md, decision 109). The 17 modules sit in scripts/ today and the optional `mg_offline_experiment` target (src/CMakeLists.txt) copies 13 of them into the package; Python tests sit in tests/cli.

Order of work. First capture: run the F03 fault pack and the 17-module inventory on the old layout and keep the outputs as the reference. Then extract in small steps, one commit each: (1) source digest and scope checks, (2) event and readback checks, (3) receipt and manifest checks. Each step adds or extends a `midigenesis` command in the core and replaces the matching Python code with a call to it; after each step the fault pack and the module run are compared with the reference. Last, move the modules and their Python tests under scripts/experiments/mgchart/ with `git mv`, update the copy list of `mg_offline_experiment` so the packaged names stay the same, and update docs/cli/README.md.

Rollback: each step is one commit; reverting it restores the Python path it replaced, and the comparison stays green.

Constitution check: Principle I (native tooling, C++ and CMake first), II (offline core) and the CLAUDE.md Python rule. The no-Python-tooling allow-list is not changed. Pass.

Tests: `core.chart_validation` (the moved checks), `cli.mgchart_modules_parity` (17 modules against the F03 reference), `governance.r6_no_python_tooling` unchanged, plus the existing `core.experiment_contract`, `cli.chart_write` and `cli.chart_midi_analysis`.
