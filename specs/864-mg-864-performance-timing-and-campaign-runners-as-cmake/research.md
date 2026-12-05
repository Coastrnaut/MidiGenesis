# Research: Performance, timing and campaign runners as CMake scripts (MG-864)

## R1 Running programs with a timeout from CMake

- Decision: `execute_process(COMMAND ... TIMEOUT <s> RESULT_VARIABLE rc OUTPUT_FILE ... ERROR_FILE ...)`.
- Rationale: CMake kills the child at the timeout and sets `rc` to a text ("Process terminated due to timeout"), so a
  timeout is detected as a non-integer result. Naming the same file for OUTPUT_FILE and ERROR_FILE merges both pipes
  (old `> log 2>&1`).
- Alternatives: `cmd /c` redirection or `Start-Process` (rejected: not portable, banned by the owner rule).

## R2 Wall-clock time

- Decision: `string(TIMESTAMP t "%s.%f" UTC)` before and after each program; difference in microseconds with
  `math(EXPR)` (64-bit), printed with one decimal (timing, gate) or three (campaign).
- Rationale: `%f` (microseconds) exists since CMake 3.23; the repository requires 3.25.
- Alternatives: `cmake -E time` (prints only to stdout, coarse), PowerShell Stopwatch (rejected).

## R3 What cannot be measured portably

- Decision: drop host CPU-load sampling, concurrent compiler process counts, per-interval process CPU and working-set
  samples, `nvidia-smi` GPU probing, and the self-set below-normal priority. The guides say so. The engine's own
  campaign report keeps measured wall and CPU times (`campaignReport.totals`).
- Rationale: each needs an operating-system API (CIM, process handles) or an extra tool; the owner rule forbids them.

## R4 Benchmarks inside the consolidated test runners

- Finding: the gate manifest names benchmarks (`studio_baseline`, `frame_budget_bench`, ...) that are programs inside
  `mg_studio_tests` / `mg_qt_tests` (tests/cmake/MidiGenesisTestRunners.cmake), so the PowerShell runner, which looks
  for `<bench>.exe`, reports every benchmark as a missing executable on the current tree.
- Decision: keep `<bench><suffix>` first, else ask each runner `--list` (one program name per line) and start
  `<runner> <bench> <args>`.

## R5 Exit codes in script mode

- Decision: `cmake_language(EXIT <code>)` (CMake 3.29+); older CMake falls back to `message(FATAL_ERROR)` (exit 1).

## R6 Test without real benchmarks

- Decision: a standard C++ stand-in program copied under the benchmark and runner names. It answers `--list`, writes
  the recorded baseline report to `--out`, records its arguments and platform, and can sleep or exit with a code. A
  tiny fixture CMake project times all eight steps in seconds; the campaign cases use the real `midigenesis` CLI with
  the existing small campaign fixture.
