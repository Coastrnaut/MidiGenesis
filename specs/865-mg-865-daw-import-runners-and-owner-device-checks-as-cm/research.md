# Research: DAW import runners and owner device checks as CMake scripts

## R1 Running a program with a timeout from CMake
- Decision: `execute_process(COMMAND ... TIMEOUT <s> RESULT_VARIABLE rc)`; on timeout CMake stops the child and `rc`
  holds a text ("Process terminated due to timeout"), not a number.
- Rationale: standard CMake, kills the child at the deadline, no cmd/powershell.
- Alternatives: the PowerShell process watcher (Win32 window messages) - removed by the portable rule.

## R2 Environment for a child process
- Decision: `set(ENV{NAME} value)` in script mode; execute_process children inherit it.
- Alternatives: `cmake -E env` wrapper - one more process, same effect.

## R3 Exit codes from `cmake -P`
- Decision: `cmake_language(EXIT <code>)` (CMake 3.29+, installed 4.4); fallback `message(FATAL_ERROR)` (exit 1).
- Rationale: keeps the PowerShell exit codes 0/1/2/3 and adds 4 (skipped).

## R4 Remote Desktop detection
- Decision: `$ENV{SESSIONNAME}` matching `^RDP-`.
- Rationale: portable; the Win32 `GetSystemMetrics(SM_REMOTESESSION)` call is not allowed. Limitation recorded.

## R5 Host facts
- Decision: `cmake_host_system_information(QUERY OS_NAME OS_RELEASE OS_VERSION PROCESSOR_NAME)`; GPU name and driver
  come from the renderer line the benchmark prints.
- Alternatives: CIM queries via PowerShell - not allowed.

## R6 REAPER quit without a save prompt
- Decision: the Lua script opens an empty scratch project with `Main_openProject("noprompt:<path>")`, then runs
  action 40004 (File: Quit REAPER). The execute_process timeout is the backstop.
- Alternatives: killing REAPER from the runner (old behaviour) - needs a process API; the timeout does it instead.

## R7 Multi-track MIDI import question in REAPER
- Decision: not automated; the owner sets REAPER's MIDI import preference once (or answers by hand). Documented.
- Rationale: answering a dialog needs Win32 window messages.

## R8 Waiting for Live's done file
- Decision: loop `if(EXISTS)` + `execute_process(COMMAND ${CMAKE_COMMAND} -E sleep 2)` with a wall-clock deadline
  from `string(TIMESTAMP ... "%s" UTC)`.

## R9 Checking dry runs start nothing
- Decision: a stand-in program (`mg_owner_standin`, standard C++) records every start in a marker file; the test
  passes it as REAPER and checks the marker is absent after each dry run; GPU/MIDI dry runs never run `--list`.

## R10 Hyper-V script without the shared helper file
- Decision: inline the ten helper functions it uses into `hyperv-clean-vm.ps1` (owner-only PowerShell exception).
- Alternatives: keep `owner-common.ps1` - violates "no .ps1 except hyperv-clean-vm.ps1".
