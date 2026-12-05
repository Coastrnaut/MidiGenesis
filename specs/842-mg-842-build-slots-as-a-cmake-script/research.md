# Research: Build slots as a CMake script (MG-842)

- Decision: `cmake -P` script with `execute_process` for git and configure. Rationale: owner portable rule; CMake is
  already required; MG-841 set the pattern (cmake/gate.cmake). Alternatives: a C++ tool (needs a build before the
  slot can be prepared, chicken-and-egg for a fresh clone); Python (owner: C++/CMake first).
- Decision: standard output lines via `cmake -E echo`, refusals via `message(FATAL_ERROR)`. Rationale: `message()`
  writes to standard error; the ps1 writes its status lines with Write-Output (stdout); refusals exit 1 in both.
- Decision: pre-merge command from cache variable `PREMERGE_COMMAND` (program plus leading args) with the standard
  arguments appended. Rationale: R6-266 design; switch to mg_ledger premerge without touching the script.
- Decision: no core preset; CORE=ON warns only. Rationale: B6 and the R6-266 design ("no core preset").
- Decision: the check's exit code is returned with `cmake_language(EXIT)` (CMake >= 3.29; installed 4.4). Rationale:
  the ps1 returns the check's code for -Check.
- Decision: parity proven by a throwaway harness outside CTest. Rationale: the comparison needs PowerShell, which
  the portable rule forbids in new code and CMake; CTest tests prove the CMake behaviour against fixed expectations.
- Decision: test configure through a tiny `project(NONE)` preset. Rationale: proves the configure path without
  building the product tree in a scratch repository (B6, time).
