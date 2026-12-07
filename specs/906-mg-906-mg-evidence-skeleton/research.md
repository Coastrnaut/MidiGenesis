# Research: mg_evidence skeleton (MG-906)

## D1 JSON value
- Decision: mg_core `mg::Json` (std::map, sorted keys) for parsing and values; a Python-compatible writer in tools/evidence.
- Rationale: plan v3 and the inventory say mg_evidence links mg_core for JSON; every Python output this group ports is
  written with `sort_keys=True`, so key order from the sorted map equals Python's (UTF-8 byte order equals code point order).
- Alternatives: mg_ledger's ordered value (keeps insertion order, not needed; would split JSON handling in two).

## D2 Python float repr
- Decision: `std::to_chars(..., chars_format::scientific)` for the shortest round-trip digits, then Python's repr layout:
  fixed notation when the decimal exponent is in [-4, 16), otherwise `d.ddde+XX` / `de-XX` with at least two exponent
  digits; `.0` added to integral fixed values; `-0.0` kept.
- Rationale: core `Json::dump` uses the shortest of fixed and scientific, which differs from Python (100000.0 vs 100000,
  1.2345678901234568e+17 vs 123456789012345680).
- Alternatives: snprintf("%.17g") then trim (not shortest; differs from repr).

## D3 Process helper
- Decision: wrap `mgledger::runGit` and `mgledger::runProgram` (link mg_ledger_lib).
- Rationale: tools/ledger/process.cpp is the allowlisted shell-launch site; quoting rules (no `%` or `"` on Windows) are
  already reviewed. mg_ledger_lib links nothing, so the Qt-free guard is unaffected.
- Alternatives: a new popen site (new allowlist entry); CreateProcess (Windows-only call, not allowed in tools/).

## D4 ASCII escapes
- Decision: `pretty` and `compact-ascii` escape every non-ASCII code point as `\uXXXX` (surrogate pairs above U+FFFF,
  lowercase hex, as Python); control characters as Python (`\n`, `\r`, `\t`, `\b`, `\f`, else `\u00XX`); `/` not escaped.
- Rationale: byte identity with `json.dumps` defaults.

## D5 Guard proof
- Decision: tools/evidence/CMakeLists.txt defers `mg_assert_qt_free(mg_evidence)` to the end of the top-level configure
  (as src/CMakeLists.txt does for mg_core), so a tree in which mg_evidence reaches Qt or a network library does not
  configure at all. `governance.r7_evidence_no_qt` (cmake -P) then (1) checks that the deferred guard call for
  mg_evidence is present in tools/evidence/CMakeLists.txt and that the target links only mg_core and mg_ledger_lib,
  and (2) configures a compiler-free scratch project (tests/evidence/no_qt_project, the build.qt_free_core_guard
  pattern) whose fake mg_evidence links a fake mg_core plus one planted case each: clean (configures), a Qt target
  (refused, chain named) and ws2_32 (refused, chain named).
- Rationale: script mode cannot create targets; the scratch-project pattern is the reviewed one (B6).
- Alternatives: parsing the build's link command lines (generator-specific).
