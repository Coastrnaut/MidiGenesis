# Research: MG-862 (R6-280)

## R1 Where the ported checks live
- Decision: four subcommands of mg_repo_check, one source file each in tools/repo_check/checks/ (the two DAW
  comparers share one file and register two subcommands).
- Rationale: the MG-836 framework is the agreed home of repository checks (one program, glob-registered checks,
  batch parity governance).
- Alternatives: a separate program per check (rejected: more targets, outside the batch parity check).

## R2 SMF reader for the DAW comparers
- Decision: compile the independent oracle sources tests/oracles/fileformat/smf.cpp and sha256.cpp into mg_repo_check.
- Rationale: the plan requires the independent C++ SMF oracle of R6-286, not mg_core's reader; both files are standard
  C++ only and self-contained; mg_repo_check is not an oracle target, so the oracle independence rule is unaffected
  (the oracle code still includes no product header).
- Alternatives: mg_core's MIDI reader (rejected by the plan); running the mg_oracle_smf program (rejected: it has no
  dump interface for these fields, and mg_repo_check starts no process).

## R3 Python-faithful output
- Decision: a batch-local header-only value type with Python equality, ordering, repr/str, `.6f`, round and
  json.dumps(indent=2, sort_keys=True).
- Rationale: comparison.json and the defect lines embed Python reprs (`80` vs `96.0`, `['a', 'b']`, tuples); byte
  identity needs the exact rules. CPython float repr is the shortest round-trip string (std::to_chars gives the same
  digits) with exponent form for exp < -4 or >= 16; round(x, n) and format(x, '.nf') are correctly rounded
  (std::to_chars fixed precision is exact too).
- Alternatives: MG-845's helpers/py_json.h (not merged yet; reuse later); the oracle pyval.cpp (no dicts or dumps).

## R4 Running role_tool_use_check
- Decision: a batch-local `cmake -P` driver runs the program with execute_process and passes the saved JSON to the
  subcommand with `--table`; the registration joins MG_REPO_CHECK_REGISTRATIONS.
- Rationale: mg_repo_check starts no process (framework rule); the portable rule routes programs through CMake.
- Alternatives: MG-845's mg_add_repo_tool_check (unmerged, parallel batch); a build-time custom command (rejected:
  hides a failing tool behind a build failure).

## R5 Planted cases
- Decision: no Python harness drives these checks, so planted cases are new: built by the evidence parity driver for
  the side-by-side run, and mirrored in each subcommand's --self-test (run by governance.r6_repo_check_helpers).
- Rationale: FR-007 and FR-010 without new test names.
