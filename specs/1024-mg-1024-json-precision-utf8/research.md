# Research: MG-1024

## R1. Opt-in strictness instead of changing the default
- **Decision**: two `Limits` switches (default off) and `parseStrict`.
- **Rationale**: the default reader feeds fixture-hashed outputs; spec FR-010 forbids output changes and the planning
  note §9 Q3 makes a default switch an owner/PM decision (FR-011).
- **Alternatives**: strict by default (behaviour change, rejected now); a separate strict parser class (duplicate code).

## R2. Where the int64 overflow is detected
- **Decision**: in `number()`, when the literal has no fraction or exponent and `std::from_chars` into int64 returns
  `errc::result_out_of_range`. Fact: src/core/json.cpp:241-245 falls back to double today.
- **Rationale**: exact point of silent loss; the fallback stays for default mode.

## R3. Exact accessor semantics
- **Decision**: Int only; Double (even integral) refused with `json.not_int`. Rationale: a record that wrote `2.0`
  wrote a float; Python's json reader gives a float too. Alternative: accept integral doubles within 2^53 (rejected:
  hides type drift).

## R4. One UTF-8 validator
- **Decision**: move the strict algorithm (src/mgl/ast_json.cpp:665-688) into `core/text.h` as `isValidUtf8` plus
  `firstInvalidUtf8`; the mgl function forwards. Same algorithm, so MGL results are unchanged.
- Other validators (src/workspace/service.cpp:226, archive_import.cpp:46, studio_music_inputs.cpp:239,
  ai/structured.cpp:275, evidence pyfmt.cpp:273, three in repo_check) are left for later moves after a per-copy
  review (they may differ, e.g. lenient surrogates).

## R5. Float spelling
- **Decision**: canonical `mg::pyjson::repr` (include/midigenesis/analysis/py_json.h:17, mg_core). The repo_check copies
  (helpers/py_json.h:154 returns `nan`/`inf`; checks/ux_json.cpp:174 returns `NaN`/`Infinity`) keep their non-finite
  spellings and forward finite values only after the parity sweep passes. Fact (src/analysis/py_json.cpp:12-14):
  `pyjson::repr` itself spells NaN/infinity as `NaN`/`Infinity`, the same as ux_json.cpp, so ux_json may forward
  every value; helpers/py_json.h keeps its `nan`/`inf` branch (Python `repr` of a float, not JSON).
- Not touched: tools/evidence canonjson `pyFloatRepr` and run_render.cpp:33 (RC1), tools/ledger json.cpp:417 (no
  mg_core, S2), tests/oracles/stats/pyfmt.cpp:14 (independent by rule), r6_280_py.h and pystyle.h (renamed/reworked
  by MG-1028; moved there if identical).

## R6. Ordering proof
- **Decision**: test only. `JsonObject` is `std::map<std::string, Json, std::less<>>` (json.h:19), so keys sort by
  byte order; arrays are vectors. No code change.

## R7. Strict-mode adoption list (for the later PM decision, FR-011)
- Candidates: mg_evidence manifest/registry readers, ledger-like records, MCP request envelopes, project files.
  Confirmed from the MG-1006 caller map before the decision; not changed here.
