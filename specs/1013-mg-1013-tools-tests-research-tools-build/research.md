# Research: MG-1013

## R1 Where the tools folder goes
- Decision: `if(MIDIGENESIS_BUILD_TOOLS) add_subdirectory(tools) endif()` placed where it is today (before tests/),
  outside the tests block.
- Rationale: same creation order; the MG_EVIDENCE loop stays inside the tests block and keeps `if(TARGET mg_evidence)`.
- Alternatives: tools inside src/ (rejected, S6 order and product/tool mixing).

## R2 Tests with tools off
- Decision: configure refusal (FATAL_ERROR naming the option).
- Rationale: tests register mg_repo_check checks and need mg_ledger and mg_evidence; a silent skip would hide tests
  (no empty green). Alternatives: forcing the options ON (rejected: surprising cache edits).

## R3 Oracle warnings without product code
- Decision: separate CMake function with warning flags only; oracles never call mg_apply_flags (it adds product
  definitions such as MG_FP_CONTRACT_OFF and product-only options).
- Rationale: AC02 "warnings enforced without product link"; a CMake helper is build configuration, not product code.

## R4 Python and docs absent
- Decision: `CMAKE_DISABLE_FIND_PACKAGE_Python3/Python=ON`; source copy without docs/ (inputs listed in the spec
  Clarifications). The known docs reads (tokens.json, icons/*.svg, ia-catalogue.json in src/CMakeLists.txt:52-113; the IA catalogue was found by the test-first run) are the pending list
  for MG-1018. Note: a missing tokens.json makes `file(READ)` fail at configure; the check expects that failure to name
  only a pending path.
- Alternatives: a fake empty tokens.json in the copy (rejected: would hide the dependency).

## R5 Incremental check method
- Decision: planted Ninja project (leaf lib, shared header, two programs, one independent program); dry-run plans
  compared with hand-written sets; output removal for the stale case. Link-level research isolation from
  `cmake --graphviz` of a configure-only run of the real tree (tests off, tools on) in WORK: no product target depends
  on mg_evidence_lib, mg_ledger_lib (product = targets under src/). Header-level from `mg_repo_check dep-graph` on the
  build's compile_commands.json with `--changed tools/evidence/canonjson.h`: every listed target is a tools target.
- Rationale: reuses MG-1006's proven method; no timing.

## R6 FP planted trees
- Decision: copy the scanned files of the real tree into WORK (the r7 script collects CMakePresets.json, CMakeLists.txt,
  cmake/*.cmake, src|tools|tests CMake files), plant one flag per tree in the new blocks, run the r7 script with
  ROOT=<planted> and require failure; the r7 script's own planted trees still run in governance.r7_fp_flags.
- Note: the r7 script also runs its own internal planted trees on every call; that is harmless.
