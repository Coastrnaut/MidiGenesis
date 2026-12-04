# Scripts consolidation plan (research proposal, 2026-12-04)

Owner request (2026-12-04): fewer scripts for a developer to learn, PowerShell ported to Python, and anything that
is not a product or check tool moved into docs/lab. Under the agreed split, research wrote this plan and the
inventory, and engineering makes every change under `scripts/`, `.github/`, CMake and `tests/` as chores. The full
per-file table (115 files, callers with CTest names and `file:line`) is in
[cleanup-2026-12/scripts-inventory.md](cleanup-2026-12/scripts-inventory.md); the docs inventory is beside it.

## What is there now

115 tracked files: 96 Python, 15 PowerShell, 3 JSON, 1 Lua. 78 are CTest check bodies, which a developer never runs
by hand. The rest are engineering tools a developer currently has to learn one by one: gates, build slots, ledger,
evidence, Spec Kit binding, goldens, timing, release and packaging, DAW and owner checks. CI calls no script
directly, only ctest, so every script reaches CI through a CTest path.

| Verdict | Files |
|---|---|
| Keep as a CTest check (later moves to `scripts/checks/`) | 78 |
| Keep as a library (`scripts/lib/`) | 3 |
| Keep as a data or DAW asset | 5 |
| Keep as an entry point (`ledger.py`) | 1 |
| Merge into an entry point as a subcommand | 11 |
| Port PowerShell to Python and merge | 10 |
| Port PowerShell to Python (owner tools) | 2 |
| Keep as PowerShell (no standard-library equivalent) | 2: `validate_musicxml.ps1` (MSXML/.NET XSD), `owner/hyperv-clean-vm.ps1` (Hyper-V, PowerShell Direct) |
| Delete after the port | 1: `owner/owner-common.ps1` |
| Move to docs/lab (no callers) | 2: `register_layout_measure.py`, `source_register_replay.py` |

## Target: four entry points

All run with `python -I`, standard library only, offline.

| Entry point | Subcommands | Replaces |
|---|---|---|
| `scripts/dev.py` | `doctor`, `build`, `test`, `gate`, `slot`, `premerge`, `goldens`, `lab-bin`, `timing`, `perf-gate`, `campaign`, `check <name>` | preflight.ps1, run-gates.ps1, check-repro.ps1, agent_slot.ps1, premerge_check.py, generated_files.py, update_goldens.py, repin_cause_check.py, lab_bin_drop.py, build_timing.ps1, run-performance-gate.ps1, run-campaign.ps1, the hand-typed build and ctest lines |
| `scripts/ledger.py` | today's commands plus `evidence`, `bind`, `ci-evidence`, `round bootstrap`, `after-update` | feature_evidence.py, speckit_feature.py, ci_evidence.py, round6_bootstrap.py, and the three commands run after every ledger change |
| `scripts/release.py` | `package-check`, `sbom`, `attribution`, `distribution`, `offline-probe`, `quality-gate`, `readiness`, `gate-evidence`, `regression`, `daw`, `owner` | check_package.py, sbom.py, qt_attribution.py, distribution_check.py, offline_probe.py, quality_gate.py, release_readiness.py, gate_evidence_check.py, release_regression.ps1, daw/*, owner/* |
| `scripts/checks/` | not run by hand; CTest bodies in `perf/`, `docs/`, `rounds/`, `r6/`, `daw/` | the 78 check files at the top of `scripts/` |

A `scripts/README.md` lists the three commands and what each subcommand does. A new developer then needs
`cmake --preset`, `ctest --preset`, `dev.py` and `ledger.py`, as [CONTRIBUTING.md](../../../CONTRIBUTING.md) shows.

## PowerShell ports

| Script | Python approach | Effort |
|---|---|---|
| run-gates.ps1 | `subprocess` writing raw bytes to the log file, `hashlib`, the same manifest keys and order, `git worktree` | 1-1.5 d with the equivalence test |
| agent_slot.ps1 | subprocess git and cmake, same refusal rules, keep the `MG_PYTHON` override | 0.5 d |
| release_regression.ps1 | shared step runner with run-gates, `env=` for TEMP/TMP | 0.5 d |
| build_timing.ps1 | `BELOW_NORMAL_PRIORITY_CLASS` creation flag, `typeperf`/`tasklist` sampling | 0.5 d |
| run-campaign.ps1 | `Popen`, CPU time via ctypes `GetProcessTimes`, optional nvidia-smi | 0.5 d |
| preflight.ps1, check-repro.ps1, run-performance-gate.ps1 | `vswhere -format json`, `platform`, subprocess timeouts | 0.5 d together |
| daw/run_reaper_import.ps1, daw/run_ableton_import.ps1 | ctypes `EnumWindows`/`PostMessageW`, shutil, `tasklist` | 1 d, REAPER part needs the owner's machine to verify |
| owner/gpu-console-check.ps1, owner/midi-device-check.ps1 (+ common) | `SESSIONNAME`/`GetSystemMetrics(SM_REMOTESESSION)`, subprocess; rewrite `owner_scripts_check.py`, which parses .ps1 today | 0.5-1 d |

Total about 5-6 engineer-days. The agents' `cmd //c "start /belownormal /wait /b ..."` pattern becomes
`dev.py build --below-normal -j 8`.

## Migration order

Old names keep working until the last step.

1. Add `dev.py`, `release.py` and the new `ledger.py` subcommands as thin dispatchers that call the existing files,
   plus `scripts/README.md`. No CTest, CI or CLAUDE.md change.
2. Add `scripts/lib/_paths.py` (find the root by walking up to `CMakePresets.json`) and switch the 76 scripts that
   use `parent.parent` and the 33 that edit `sys.path`. One gated commit, behaviour unchanged.
3. Port each .ps1 behind a three-line shim that maps the old parameters. For run-gates, prove the manifest is the same
   with `governance.run_gates_worktree` plus one shadow gate on the same commit. Do this between scheduled gates,
   never while a gate worktree runs.
4. Engineering switches CLAUDE.md, agent briefs and docs/guides to the new commands in one commit, together with the
   `docs.*` checks that assert script paths (guide_facts_check, docs_check, release_docs_check, owner_scripts_check).
5. Move the checks into `scripts/checks/` in batches, one CMake file per batch (about 140 CMake lines in 27 files,
   70 test harnesses with hard-coded paths), leaving a `runpy` stub at each old path for one round. Re-run configure.
   One gate per batch.
6. Move the two scripts with no callers to `docs/lab/eng-support/tools/`.
7. Remove the shims and stubs under a new MG id after a round with no callers.

## Risks

1. run-gates.ps1: its manifest is the contract with `ledger.py record`, and a gate may be running.
2. agent_slot.ps1: up to six live slots use it, and `-Release` runs the pre-merge check.
3. `ledger.py` module layout: 14 scripts and 14 test harnesses import it.
4. About 140 CMake paths and 70 harnesses that CI runs through ctest.
5. Docs checks that assert the script paths written in the guides.

## Documentation moves that need engineering

These files are read by a check, CMake or product code, so moving them is an engineering chore with the check change
in the same commit.

| File | Read by | Proposed place |
|---|---|---|
| `examples/` | `scripts/docs_check.py:41` (`docs.check`), README, tutorial.md | `docs/lab/examples/` or keep at the root as a user-facing folder |
| `docs/guides/owner-validation.md`, `docs/guides/listening-loop.md` | `governance.owner_scripts`, `owner_walkthrough`, `final_reconcile` | `docs/lab/owner/` |
| `docs/catalog/integration.md`, `docs/catalog/semantic-diversity.md` | generated by `tests/tools/catalog_tool.cpp` | `docs/lab/catalog/` |
| comment naming `docs/orchestration/revision-specialist.md` | `include/midigenesis/orchestration/revision_specialist.h:16` | update to the new docs/lab path after the research move |
