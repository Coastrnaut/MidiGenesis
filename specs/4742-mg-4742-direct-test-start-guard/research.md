# Research: MG-4742

## R1 Where is the variable set for a direct start?

- **Decision**: in `prepareHeadlessStart`, the first call of the runners' `main`.
- **Rationale**: all test programs of the three runners pass it, before the chosen program; it already sets variables that children
  inherit. The product reads the guard at each use, so nothing has read it earlier.
- **Alternatives considered**: in each test program (hundreds of places); in a shell script (a direct start does not use one).

## R2 What happens to an explicit value?

- **Decision**: `1` kept; `0` kept with one line; anything else becomes `1` with one line.
- **Rationale**: `hybrid_run` and `provider_smoke` are runner programs that contact a real model on purpose, so a way to turn the guard
  off is needed. In the product every value but `1` means off, so `true` or `on` would silently mean the opposite of what was meant.
- **Alternatives considered**: always `1` (breaks the two tools); keep any value (a misspelling drops the guard).

## R3 Workflow files

- **Decision**: a top-level `env:` entry in all three.
- **Rationale**: direct starts found: Windows "Diagnose test_studio per function" and "Rerun failed Qt tests with their QTest log"; Linux "Runner C
  runtime (glibc) vs the Linux pin sets" (`mg_core_tests r7_stats_check math_runtime`); macOS the same start in the core job. One entry covers these
  and later steps. The Linux package step starts the installed programs with an emptied environment (`env -i`), so it sets
  the variable again on those two lines; the check refuses any other `env -...`.
- **Alternatives considered**: an entry in each step (a new step would forget it).

## R4 The second list of settings

- **Decision**: any entry of `ENVIRONMENT_MODIFICATION` whose name is the variable, in any case, is a defect.
- **Rationale**: CTest applies this list after `ENVIRONMENT`, so `unset:`, `set:0`, `reset:` or a string operation can change the value.
  Windows compares names without case. The same holds for a differently spelled name in `ENVIRONMENT`.

## R5 Test programs that do not go through `mg_headless.h`

Read from every `add_executable` under `tests/` and `cmake/MidiGenesisOracles.cmake`. "Live" means: can it reach a real model or a stored key by
itself?

| Programs | What they are | Live |
|---|---|---|
| `mg_real_run` | the paid-run client, on purpose its own program, never a test. It does call `prepareHeadlessStart`, with "leave the variable as given" | yes, by design and only with its own approvals: `--backend api` with a key share, `--backend cli --cli-program FILE` without `--mock yes` |
| `mg_cli_mutant`, `mg_tool_standin` | forward to the real command-line program | only through that program, which inherits their environment |
| `mg_evidence_g005`, `mg_evidence_kit_planted` | `mg_evidence` with one extra test operation | they can start studio commands, which inherit their environment |
| `mg_evidence_harmonise_test`, `_fidelity_test`, `_contract_options_test`, `_groove_reference_test`, `_lakh_test`, `_giga_test`, `_lakh_stats_test`, `_musician_test`, `_status_guard_test`, `_history_test`, `_job_timing_test`, `_spend_reconcile_test`, `_entries_tests`, `_e32_nonfinite_tests`, `_e31_empty_arm_tests`, `_r8_call_provenance_tests`, `mg_ne6_test` | tests of the evidence tools on planted folders | not by themselves; several start `mg_evidence` on planted folders |
| `mg_evidence_standin_cli`, `mg_kit_fake_child`, `mg_kit_hex2bin`, `mg_kit_plant_bundle`, `mg_ne6_cell_stub`, `mg_studio_failure_standin`, `mg_start_failure_standin`, `mg_package_standin`, `mg_perf_standin`, `mg_owner_standin`, `mg_fake_reaper` | stand-ins and fixture writers | no |
| `mg_mgid_test`, `mg_r8_read_trace_fixture`, `mg_error_mode_probe` | small helpers | no |
| `mg_test_bounded_child` | the child that the tests of the bounded start run; standard library only | no |
| `mg_budget_journal_check` | the check of the budget journal, which also starts itself again; `mg_core` only, so no network and no key store | no |
| `net_probe_extension` | opens local sockets to prove that an extension has no network | no model, no key |
| `mg_oracle_*`, the DAW checks `delta_check`, `pack_check`, `rp218_fixtures` | independent checkers without product code | no |

Programs of the three runners that contact a real model on purpose: `hybrid_run` and `provider_smoke` (`mg_qt_tests`); they now need
`MG_NO_LIVE_CALLS=0`. The code of `mg_real_run` is also a library driven inside `mg_qt_tests`; there the runner's guard holds.

The tool loop `tests/tools/cli_bridge/cli_tool_loop.cpp` asked only for the variable before it started a program. Its callers: the
tests of `mg_qt_tests` (marked stand-ins) and `tests/tools/real_validation.cpp` (`mg_real_run --backend cli`, the approved experiment
lanes). It now starts marked stand-ins only, unless the second caller asks for a real program (FR-009).

Under CTest all of them have the guard. Started by hand, the second, third and fourth rows run without it: follow-up for the lead.
