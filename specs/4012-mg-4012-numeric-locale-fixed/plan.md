# Implementation Plan: Numbers are read the same on systems that use a decimal comma

**Branch**: `feat/mg-4479-4635-lock-ref-write-order` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

Two parts. (1) One shared function sets the C library's number format back to the plain C form; each program with a Qt
application object calls it on the line after the object. (2) Money, caps and limits are read by one plain-decimal reader
that never looks at the locale and refuses text not read to its end, so the cap stays right even without (1).

## Technical Context

**Language/Version**: C++20; the reader and the function are Qt-free (src/core), so mg_core stays free of Qt
**Primary Dependencies**: `std::from_chars` for double (already used by src/core/json.cpp:253 on all three CI platforms);
`std::setlocale(LC_NUMERIC, "C")`
**Testing**: CTest; a cmake script test through `midigenesis_ws` (pattern tests/cli/studio/branch/merge_locked_bars.cmake);
a C++ unit test for the reader; a source check
**Target**: midigenesis_ws, midigenesis_ws_mcp, midigenesis_studio, the visual host, real_validation; Windows primary,
Linux and macOS dev
**Constraints**: Windows bytes unchanged; no new person-visible text; no build until the lead names a slot

## Constitution Check

- Qt-free core: the new file in src/core uses only the C++ library. PASS
- Spend limits: the cap reading gets stricter, never looser; a refused cap pins nothing and sends nothing. PASS
- Offline default, no provider call: the tests run `factory plan` only (no send). PASS
- Windows byte identity: Windows never had a comma reader in these programs; the reader gives the same doubles for plain
  decimals (from_chars and strtod round the same way for these inputs). PASS
- Tests with plants: one per acceptance point. PASS

## Design

1. src/core/plain_number.h/.cpp:
   - `bool readPlainDecimal(std::string_view text, double& out)`: digits with at most one point, not first or last,
     `std::from_chars` to the last character; false otherwise (a comma, a space, a sign, trailing text).
   - `void useCNumberFormat()`: `std::setlocale(LC_NUMERIC, "C")`; only LC_NUMERIC.
2. Calls on the line after the application object: src/cli_ws/main.cpp (two objects), src/cli_ws/mcp_main.cpp,
   src/gui/main.cpp, src/visualhost/main.cpp, tests/tools/real_validation_main.cpp.
3. Reads moved to `readPlainDecimal`, each keeping its existing message and range:
   - src/ai/factory/factory_run.cpp:568 (cap and worst case; the character check before it stays)
   - src/cli/factory_batch_cli.cpp:97 (`percent`)
   - src/cli/lifecycle_cli.cpp:185-186 (budget, reserve); :153-155 (hours) are amounts of time and move too
   - tools/evidence/spend_stream.cpp:185 (cap), tools/evidence/lane_switch.cpp:264 (weekly percent),
     tools/evidence/poll/poll_main.cpp:440, :482 (waits)
   - src/cli_ws/ws_cli.cpp:2394, :2424 (--tempo: an option, so read to its end as well; the message for :2424 stays
     "--tempo must lie in 40..200 BPM"; :2394 ignores an unreadable tempo as today)
4. Not moved (fixed by the call): src/ai/ai.cpp prompt reading, src/composer/brief.cpp, analysis and evidence readers of
   numbers the programs wrote themselves.
5. .github/workflows/linux-ci.yml: in the shard job, a step "Make the comma locale (MG-4012)" (`sudo locale-gen
   de_DE.UTF-8` or `localedef -i de_DE -f UTF-8 de_DE.UTF-8`) before "Test Release (offscreen)", and
   `MG_REQUIRE_COMMA_LOCALE=1` on the test step.

## Testing

- `core.plain_decimal` (tests/core/test_plain_decimal.cpp): "10", "1.90", "0.50", "92.5" read; "1,90", "1.90x", " 1.9",
  "1.9.0", ".5", "5.", "-1", "" refused; on Windows and elsewhere the test sets a comma locale inside its own process
  (`setlocale(LC_NUMERIC, "de_DE.UTF-8")` or "German_Germany.1252"; skip code 77 when none exists) and reads the same.
- `cli.numeric_locale` (tests/cli/numeric_locale.cmake): runs `midigenesis_ws` with `LC_ALL` set to a comma locale found
  by `locale -a` (de_DE.UTF-8, fr_FR.UTF-8, de_DE.utf8); none found → prints "not run: no comma locale" and exits with
  SKIP_RETURN_CODE 77, or fails when MG_REQUIRE_COMMA_LOCALE=1. Cases: `factory plan --cap-usd-eq 10 --cell-worst-usd-eq
  1.90` pins 10 and 1.9 in run.json (AC-6); 0.50 accepted as 0.5; "1.90x" and "1,90" refused, no run.json; `compose
  --tempo 92.5` stores 648649; a brief with "92.5 bpm" in its prompt text stores 648649 (AC-1); the over-limit tempo line
  prints "210.5 BPM" (AC-3); the interface language unchanged (AC-4: `LC_MESSAGES` still the comma locale, read through
  the messages setting the program reports, or, if it reports none, the source check below that only LC_NUMERIC is set);
  one fixed plan's MIDI hash equal under C and the comma locale (AC-5). Windows: registered with label `unix_only` or skips
  with its own message.
- `governance.numeric_locale_calls` (row in an existing source check under tools/repo_check): each of the six files calls
  `useCNumberFormat()` on the line after the application object; a file that makes an application object without it is red
  (AC-2).
- Plants (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4012-plant-0N-*.patch): 01 the call removed (AC-1, AC-5 red); 02 the call
  before the object (AC-2 red; on Linux also AC-1); 03 the locale set again after the call (AC-3 red); 04 `LC_ALL` set instead
  of `LC_NUMERIC` (AC-4 red); 05 factory_run back to strtod (AC-6 red: pinned 1); 06 the end not checked in the reader
  (core.plain_decimal red on "1.90x").

## Project Structure

```text
src/core/plain_number.h/.cpp
src/cli_ws/main.cpp, src/cli_ws/mcp_main.cpp, src/gui/main.cpp, src/visualhost/main.cpp, tests/tools/real_validation_main.cpp
src/ai/factory/factory_run.cpp, src/cli/factory_batch_cli.cpp, src/cli/lifecycle_cli.cpp, src/cli_ws/ws_cli.cpp
tools/evidence/spend_stream.cpp, tools/evidence/lane_switch.cpp, tools/evidence/poll/poll_main.cpp
tests/core/test_plain_decimal.cpp, tests/cli/numeric_locale.cmake, a row in tools/repo_check
.github/workflows/linux-ci.yml
```
