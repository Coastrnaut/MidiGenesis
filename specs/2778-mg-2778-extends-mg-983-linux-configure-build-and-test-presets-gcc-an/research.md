# Research: MG-2778

## R1 Where the value lives
- Decision: check only `macos-base`; children must not set it.
- Rationale: CMake presets merge `cacheVariables` along `inherits`; one value in the base reaches every macOS preset.
  The current file has `macos-base` (Darwin condition, 26.0), `macos-appleclang` (inherits base) and
  `macos-appleclang-core` (inherits appleclang).
- Alternatives: allow equal values in children (rejected: two places to change, spec Clarifications).

## R2 Minimum version 26
- Decision: major >= 26.
- Rationale: the `macos-base` description states libc++ floating-point `std::from_chars` needs macOS 26.0; 585ee0a555
  first set 14.4 (MAC-PKG-001 proposal 14.0) and it was raised since.
- Alternatives: accept any version (rejected: 14.x would build binaries that fail at load on the needed symbol).

## R3 Planted copies
- Decision: build them at run time with `string(JSON SET/REMOVE)` from the real file.
- Rationale: they follow the file as it changes; nothing planted is committed. Same pattern as `linux_presets_test.cmake`
  (planted files in WORK).

## R4 Test names and registration
- Decision: `backlog.r8_505.ac01`, `backlog.r8_505.ac02` (ledger acceptance names), label `governance`, timeout 120,
  registered in `tests/governance/CMakeLists.txt` like `backlog.r8_492.ac01`.
- Rationale: build-independent, runs in the gate's product suite (no `history` or `full` label).
