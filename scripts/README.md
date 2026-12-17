# scripts/

What this is: notes on the repository's scripts folder: the remaining owner and experiment helpers, and where the
tooling moved.
How to run it: most tooling now runs as CMake scripts and C++ tools (`cmake -P ...`, `mg_repo_check`, `mg_ledger`), as
listed below.

The repository's tooling is C++ and CMake (owner, 2026-12-04, docs/lab/process/scripts-consolidation-plan.md). The
checks live in `mg_repo_check` (tools/repo_check), the ledger and its pages in `mg_ledger` (tools/ledger), and the
runners in CMake scripts:

| Task | Command |
|---|---|
| Batch gate | `cmake --workflow --preset gate` (inputs from `MG_GATE_*` variables) or `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN [-DGATE_WORKTREE=ON] [-DGATE_COMMIT=<rev>] [-DGATE_STEPS=a,b] -P cmake/gate.cmake` |
| Warm build slots | `cmake -DSLOT=N -DBRANCH=<branch> -P cmake/agent_slot.cmake`, `-DACTION=check`, `-DACTION=release`, `-DACTION=list` (default pre-merge check: `mg_ledger premerge`) |
| Build and test tokens | `cmake -DMODE=try -P cmake/build_token.cmake -- <full build or full ctest command>` (at most 5 machine-wide; in Git Bash write `cmd //c`, not `cmd /c`, for a wrapped `cmd` command) |
| Ledger | `mg_ledger record|set|validate|wording|repath|registration-unchanged|current|real|summary|bind|premerge|evidence|owner-review --write|baseline|round|lint|extend|amend-round6` |
| Repository checks | `mg_repo_check list`, `mg_repo_check <subcommand> [--self-test]` (CTest runs them) |

CTest `governance.r6_no_python_tooling` (MG-869) fails on any Python or PowerShell file outside the allowed places and
on any guide that names a deleted script. What is still here, and why:

| Path | Why it is here |
|---|---|
| `scripts/experiments/` | Round 6 experiment and paper-evidence pipeline (owner's experiments exception); stays Python (renamed from `scripts/r6/` on 2026-12-05): the flat modules `citations.py`, `corpus.py`, `evidence.py`, `freeze.py`, `run_experiment.py`, `smf.py`, `stats.py`, `studio.py` and `validity.py`, the per-entry folders `eNN/`, `study400/`, `theory_reference/`, and `review/`, the 17-module MG-3605 offline review package (moved from `scripts/` by owner decision 109; inventory in `scripts/experiments/README.md`). No Python lives directly in `scripts/` and the old `scripts/*.py` review paths have no shims. |

Removed by MG-869 (2026-12-05): the PowerShell gate runner and its preflight and reproducibility helpers (successor
`cmake/gate.cmake`), the PowerShell slot script (successor `cmake/agent_slot.cmake`), the workspace ADR check
(successor `mg_repo_check workspace-adr`), the source register and repository file-list helpers (successors in
tools/repo_check/helpers; a private copy of the file-list helper stays with its one MG-866 importer under
tests/r6/holdout_sealed/) and the unused register layout measurement (git history keeps it).

Removed by MG-870 (2026-12-05, part A of MG-869b): the Python ledger tool and the feature evidence page generator
(successor `mg_ledger`: `record`, `set`, `validate`, `wording`, `lint`, `extend`, `amend-round6`, `current`, `real`,
`summary`, `evidence`, `owner-review --write`) and their Python test harnesses; the tests that compared them with
mg_ledger now compare mg_ledger with fixed expected outputs (`tests/ledger_cpp/ledger_cases.cmake`, fixtures under
`tests/ledger_cpp/expected/`, parity record in `specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md`).

Removed by MG-873 (2026-12-05, part B of MG-869b): the last four ledger-family scripts, `round6_bootstrap.py`
(successor `mg_ledger round bootstrap|amend`), `speckit_feature.py` (`mg_ledger bind`), `premerge_check.py`
(`mg_ledger premerge check|order|frozen`) and `baseline_check.py` (`mg_ledger baseline freeze|check|report`). The
drivers that compared them with mg_ledger now compare mg_ledger with recorded fixtures (`tests/ledger_cpp/expected/bind/`,
`tests/r6/process/expected/`; parity record in
`specs/873-mg-873-retire-the-ledger-family-python-scripts-part-b/parity.md`). `scripts/` now holds only this README and
the experiments folder.

The owner's DAW and Hyper-V tools moved out of `scripts/` on 2026-12-05 (owner request, MG-869). The DAW host scripts
live in `tools/daw/` (MG-1020, Round 8): the Ableton Live Remote Script (`ableton/MidiGenesisCheck/`, Live runs Python)
and the REAPER import script (`reaper_import_check.lua`); `cmake/owner/*.cmake` stages them from there.
`hyperv-clean-vm.ps1` (owner-only clean-VM check; Hyper-V has no portable interface) stays in
`docs/lab/engineering/owner-tools/`.

Do not add a new Python or PowerShell tool here: write a `mg_repo_check` subcommand, a `mg_ledger` command or a
`cmake -P` script instead.

## Gate evidence is local only (lead decision 2026-12-05, reversible)

Owner request 2026-12-05: `.autonomy/evidence/`, `.autonomy/checkpoints/` and `.autonomy/logs/` are no longer kept in
git (gitignored; the files stay on disk where they were written). The ledger (`.autonomy/ledger.json`),
`.autonomy/baseline/` and `.autonomy/toolchain.json` stay tracked, and the ledger process is unchanged: the gate still
writes `.autonomy/evidence/<MG>/<run>/` and `mg_ledger record MG-NNN .autonomy/evidence/MG-NNN/<run>/manifest.json`
copies each check's command, exit code, log path and log SHA-256 into the ledger.

Every check verifies an evidence file only where it is present: a recorded file that is absent (fresh clone, CI, another
machine) is counted in an info line (`mg_ledger validate`: `info: local evidence not available for N ...`), while a
present file with a wrong hash still fails, and an empty recorded path is still a defect. Generated pages
(feature-evidence.md, owner-review.md, release-readiness.md) name local evidence without linking it, so they are the
same in every checkout. Tests that read recorded reports use tracked byte copies under `tests/fixtures/records/` and
`tests/ledger_cpp/fixtures/gate-manifest-*.json`; the release page reads CI verdicts from
`docs/lab/engineering/release/ci-verdicts/` (copy a new `verify-*.json` there to publish it). Keep a local copy of
`.autonomy/evidence/real-runs-20261201/spend.jsonl` wherever paid runs use `--spend-file`, since it is no longer in git.
To undo: drop the three `.gitignore` lines and `git add` the folders again.
