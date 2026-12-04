# Research: MG-841 gate workflow preset

## R1 Six steps over two configure presets
- Decision: workflow `gate` = configure `gate` (driver project, no languages) + test `gate`; the six steps are CTest
  tests of the driver chained with fixtures.
- Rationale: CMake workflow presets require every build/test step to use the workflow's single configure preset, so
  windows-msvc and windows-msvc-core cannot both appear as workflow steps. CTest fixtures give ordering and
  stop-on-failure (a failed setup test skips every test that requires its fixture).
- Alternatives: one CTest test running all steps (no per-step progress); a build-target driver (nested MSBuild,
  buffered output); a second workflow for the core (two commands, not one).

## R2 Key order with string(JSON)
- Decision: write the manifest text directly in the required order; read with string(JSON).
- Rationale: CMake's string(JSON SET) serialises objects with sorted keys (checked: setting `zeta` then `alpha`
  prints `alpha` first), which would change the key order ledger consumers and the owner's rule rely on.
- Alternatives: post-process the sorted JSON (fragile); keep PowerShell (forbidden by the portable rule).

## R3 Raw combined logs
- Decision: `execute_process(OUTPUT_FILE f ERROR_FILE f)` with the same file; CMake documents that the same file
  receives both pipes. Hash with `file(SHA256)`, lowercase hex, same as `Get-FileHash ... .ToLowerInvariant()`.

## R4 Gate inputs
- Decision: environment variables expanded by the `gate` configure preset (`$env{MG_GATE_*}`); `cmake --workflow`
  takes no `-D`.

## R5 Job limits
- Decision: the standard `CMAKE_BUILD_PARALLEL_LEVEL` sets the gate's `-j` (default 24 as before); `agent-release`
  build/test presets with `jobs` 8 replace the hand-typed `start /belownormal ... -j 8` lines. Job pools only apply
  to Ninja and the local presets use Visual Studio, so they are not used. Process priority is not portable and is
  dropped.

## R6 Exit codes from cmake -P
- Decision: `cmake_language(EXIT <code>)` (CMake >= 3.29; the host has 4.4) so a step test returns the step's exit
  code; older CMake falls back to FATAL_ERROR (exit 1).

## R7 Preflight without vswhere
- Decision: configure a temporary probe project with `LANGUAGES CXX` and the project's own `MidiGenesisQt.cmake`;
  CMake's generator finds the compiler the same way the real build does, portably.

## R8 Golden fixture of the old runner
- Decision: the manifest_equal test compares against a real run-gates.ps1 batch-gate manifest (MG-663, six steps)
  copied byte for byte with provenance, so the CMake test never calls PowerShell; the live old-vs-new comparison runs in the
  existing Python harness that already drives PowerShell.
