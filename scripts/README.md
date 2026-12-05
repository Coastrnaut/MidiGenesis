# scripts/

The repository's tooling is C++ and CMake (owner, 2026-12-04, docs/lab/process/scripts-consolidation-plan.md). The
checks live in `mg_repo_check` (tools/repo_check), the ledger and its pages in `mg_ledger` (tools/ledger), and the
runners in CMake scripts:

| Task | Command |
|---|---|
| Batch gate | `cmake --workflow --preset gate` (inputs from `MG_GATE_*` variables) or `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN [-DGATE_WORKTREE=ON] [-DGATE_COMMIT=<rev>] [-DGATE_STEPS=a,b] -P cmake/gate.cmake` |
| Warm build slots | `cmake -DSLOT=N -DBRANCH=<branch> -P cmake/agent_slot.cmake`, `-DACTION=check`, `-DACTION=release`, `-DACTION=list` (default pre-merge check: `mg_ledger premerge`) |
| Build and test tokens | `cmake -DMODE=try -P cmake/build_token.cmake -- <full build or full ctest command>` (at most 5 machine-wide; in Git Bash write `cmd //c`, not `cmd /c`, for a wrapped `cmd` command) |
| Ledger | `mg_ledger record|set|validate|wording|bind|premerge|evidence|owner-review --write|baseline|round|lint` |
| Repository checks | `mg_repo_check list`, `mg_repo_check <subcommand> [--self-test]` (CTest runs them) |

CTest `governance.r6_no_python_tooling` (MG-869) fails on any Python or PowerShell file outside the allowed places and
on any guide that names a deleted script. What is still here, and why:

| Path | Why it is here |
|---|---|
| `scripts/experiments/` | Round 6 experiment and paper-evidence pipeline (owner's experiments exception); stays Python, in five flat modules (renamed from `scripts/r6/` on 2026-12-05). |
| `scripts/ledger.py` | Pending MG-869b (successor `mg_ledger`); the differential tests that compare against it move to fixtures there. |
| `scripts/feature_evidence.py` | Pending MG-869b (successor `mg_ledger evidence`). |
| `scripts/speckit_feature.py` | Pending MG-869b (successor `mg_ledger bind`). |
| `scripts/round6_bootstrap.py` | Pending MG-869b (successor `mg_ledger round`). |
| `scripts/baseline_check.py` | Pending MG-869b (successor `mg_ledger baseline`). |
| `scripts/premerge_check.py` | Pending MG-869b (successor `mg_ledger premerge`); kept only because `scripts/ledger.py lint` imports it. |

Removed by MG-869 (2026-12-05): the PowerShell gate runner and its preflight and reproducibility helpers (successor
`cmake/gate.cmake`), the PowerShell slot script (successor `cmake/agent_slot.cmake`), the workspace ADR check
(successor `mg_repo_check workspace-adr`), the source register and repository file-list helpers (successors in
tools/repo_check/helpers; a private copy of the file-list helper stays with its one MG-866 importer under
tests/r6/holdout_sealed/) and the unused register layout measurement (git history keeps it).

The owner's DAW and Hyper-V tools moved out of `scripts/` on 2026-12-05 (owner request, MG-869) to
`docs/lab/engineering/owner-tools/`: the Ableton Live Remote Script (`daw/ableton/MidiGenesisCheck/`, Live runs Python),
the REAPER import script (`daw/reaper_import_check.lua`) and `hyperv-clean-vm.ps1` (owner-only clean-VM check; Hyper-V
has no portable interface). `cmake/owner/*.cmake` stages the DAW scripts from there.

Do not add a new Python or PowerShell tool here: write a `mg_repo_check` subcommand, a `mg_ledger` command or a
`cmake -P` script instead.
