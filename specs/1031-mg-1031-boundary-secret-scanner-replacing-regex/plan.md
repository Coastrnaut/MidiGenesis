# Implementation Plan: Boundary secret scanner replacing regex redaction

**Branch**: `round8/mg-1031-1032-scanner` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1031-mg-1031-boundary-secret-scanner-replacing-regex/spec.md`

## Summary

Replace the `std::regex` passes of `mg::ai::redactText` and the two hand/`QRegularExpression` key maskers with one
Qt-free scanner module, `mg::ai::secretscan` (`include/midigenesis/ai/secret_scan.h`, `src/ai/secret_scan.cpp`):

1. **Free-text profile** (used by `redactText`): the same passes in the same order and with the same placeholders as
   today, each a hand scanner that reproduces the regular expression's leftmost, greedy match exactly (grammar per
   family in [contracts/secret-scan.md](contracts/secret-scan.md)), built so every pass is linear: candidates start only
   at literal anchors (`sk-ant-`, `sk-`, `gh?_`, `AKIA`, `xox?-`, `bearer`, `api`, `"`, `@`, `file:`, `\\`, `:`, `/`, `~/`),
   and each anchor's work is bounded by runs that are disjoint between anchors. Every pass writes a new output string
   (no in-place `replace` in a loop; the listed-secret loop of today is quadratic on many occurrences and is rewritten
   the same way).
2. **Order**: listed and session secrets, size limit check (8 MiB, else withheld placeholder), long-run rule (runs over
   256 characters become `[long token]` on every platform, as POSIX already does), the pattern passes, personal terms.
   The MG-488/F6-1 retry machinery (`attempt`, shortened second attempt, `runWithStack`, `kMaxDeepRegexText`) is removed
   from `privacy.cpp`; nothing can fail any more.
3. **Unicode and escaped forms** (spec FR-006..FR-008): invisible format characters join key tokens; Unicode spaces count
   as whitespace after `Bearer` and around the `api_key` separator; full-width `:`/`=` are `api_key` separators; quoted
   `api_key` values are replaced; JSON credential names are compared after decoding JSON escapes; an unterminated
   credential value is replaced to the end; a value that is not exactly `[secret]` is replaced (today a value that
   merely starts with `"[secret]"` is skipped).
4. **Key-masking profiles**: `Connect` (for `redactKey` in `claude_connect.cpp`) and `Credential` (for `redactSecrets` in
   `credentials.cpp`) keep each caller's token-end characters and kept prefixes exactly, share the token scanners
   (so they gain the Unicode rules) and add registered session secrets to `redactKey`.
5. **Tests**: a new program `secret_scan_check` (golden boundary table, Unicode fixtures, adversarial timing, mask
   profiles), a parity program `redaction_parity_check` that holds the retired regular expressions as a test-only
   oracle (header `tests/core_standalone/redaction_regex_oracle.h`), and an updated `redaction_long_input_check` whose
   1.2 MB case now runs on Windows too.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang/Apple Clang dev)

**Primary Dependencies**: standard library only in the scanner; `std::regex` only in the test oracle; Qt only in the
existing `src/qt/credentials.cpp` caller

**Storage**: N/A (the parity test writes `<build>/mg1031_parity/differences.tsv`)

**Testing**: CTest programs in the `mg_core_tests` runner: `core.secret_scan_golden`, `core.secret_scan_unicode`,
`core.secret_scan_adversarial`, `core.secret_scan_mask`, `core.redaction_parity`, `core.redaction_long_input`
(updated); regression: `core.privacy_summary`, `core.claude_connect`, `core.key_accounts`, `core.r6_tool_result_redaction`,
`core.provider_ops`, `unit.test_privacy`, `unit.test_context_minimization`, `unit.test_key_accounts`, the Qt credential
tests (`test_credentials`, `test_credentials_multikey`, `test_key_file`, `test_ai_account`) and the audit tests

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library (mg_core, `src/ai`)

**Performance Goals**: 1.2 MB redacted in < 2 s on Windows Release (expected well under 100 ms); every adversarial
1 MB input < 2 s; whole `core.redaction_long_input` < 30 s on Windows

**Constraints**: Qt-free and network-free core; no regex in `privacy.cpp`/`credentials.cpp`; no key-shaped literal and no
`apiKey"`/`api_key"` byte sequence in `src/` (the `test_credentials` source guard); fake values only, built by
concatenation in tests; existing expected outputs unchanged

**Scale/Scope**: 1 new header + 1 new source in `src/ai`; `privacy.cpp` (redactText body), `claude_connect.cpp`
(`redactKey` body), `credentials.cpp` (`redactSecrets` body) edited; `audit.cpp` unchanged in code (it calls
`redactText`; FR-011); 2 new test programs, 1 oracle header, 1 fixture table, 1 updated test, registration lines in
`tests/orchestration/CMakeLists.txt`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: standard C++20; no platform branch left in redaction (the `kRegexBoundsItsComplexity` branch goes).
  PASS
- II Local-first, deterministic, Qt-free core: the scanner is pure, deterministic, Qt- and network-free; the same output
  on every platform (today Windows and POSIX differ on long runs). PASS
- III Modular, safe optional integrations: privacy is strengthened (never weaker, FR-004); no provider is contacted;
  no silent fallback (the withheld placeholder is announced text as today). PASS
- IV MIDI correctness: not touched. PASS
- V Test-first, evidence-backed: parity oracle and golden tables written before the scanner replaces the passes; the
  difference report is evidence. PASS
- VI Honest quality: timings measured and printed, no claim beyond the measured platforms; the PRE branch is not merged
  before X06. PASS
- VII Provenance, privacy: fake values only; no key file is opened; redaction never weaker. PASS
- Shared files: S15 (the redaction call sites) edited only in function bodies; `src/CMakeLists.txt` (S6) not edited
  (per-module source glob picks up `secret_scan.cpp`; after MG-1029 the file is placed beside `privacy.cpp` in
  `src/ai/consent/`). PASS

Post-design re-check: unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1031-mg-1031-boundary-secret-scanner-replacing-regex/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/secret-scan.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/secret_scan.h       NEW: profiles, pass functions, limits, Unicode helpers
src/ai/secret_scan.cpp                     NEW: linear scanners (src/ai/consent/ after MG-1029)
src/ai/privacy.cpp                         redactText body: scanner calls; <regex> and retry machinery removed
src/ai/claude_connect.cpp                  redactKey body -> secretscan::maskKeys(Connect)
src/qt/credentials.cpp                     redactSecrets body -> secretscan::maskKeys(Credential); QRegularExpression removed
tests/core_standalone/secret_scan_check.cpp          NEW (golden, unicode, adversarial, mask cases by argv)
tests/core_standalone/redaction_parity_check.cpp     NEW (oracle parity, difference report)
tests/core_standalone/redaction_regex_oracle.h       NEW (the retired regexes, test-only)
tests/core_standalone/redaction_long_input_check.cpp updated: case 4 on every platform, timing asserted (optimised)
tests/fixtures/privacy/mg1031-expected-differences.tsv  NEW reviewed difference list
tests/orchestration/CMakeLists.txt         registrations
```

**Structure Decision**: one core module beside `privacy.cpp`; callers keep their public functions and signatures.

## Complexity Tracking

No constitution violations.
