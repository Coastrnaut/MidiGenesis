# Implementation Plan: Refused words show the word, the rule, a hint and the valid values (MG-3002)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Quote the refused enum word as written (the token text) in `mgl.parse.bad_enum`, and give `mgl.arr.unknown_instrument`
the full instrument list when no near name exists, keeping `did you mean <name>?` exactly when one does. One Qt-free test
checks planted plans and rejects two planted lines.

## Technical Context

- C++20, mg_core only (src/mgl); no Qt, no I/O change. Test: one `mg_core_tests` program.
- Offline; no provider; hand-written planted plans inside the test.

## Real code read

- src/mgl/parser.cpp:200-208 `word(what)`: returns `lower(cur().text)` and bumps, so after it `t_[p_ - 1].text` is the
  word as written. :739-745 `enumOf(what, allowed, hint)` raises `mgl.parse.bad_enum` with `"unknown " + what + " '" + *v
  + "'"` (lowercased `*v`) at `t_[p_ - 1].loc`; callers :766 voicing, :775 cadence, :917 articulation, :930 CLEAR target,
  :1033 transform, each with a hint listing the accepted words. :1260-1265 development: same message form with `*dev`,
  hint listing the eight developments. :204 the non-word `invalid value '...'` case already quotes `cur().text`
  (unchanged).
- src/mgl/arrangement.cpp:52-56 `instrumentNames()` from `theory::instruments()` (src/theory/voice_counterpoint_instruments.cpp:271,
  20 names, about 210 bytes joined). :230-236 `mgl.arr.unknown_instrument`: hint `did you mean X?` from `nearestName`
  else the three-example text. :360-364 the compile-time repeat ("validate the plan first") — unchanged.
- src/mgl/semantic.cpp:598-608 `nearestName`: case-insensitive edit distance, limit `max(2, len/3)`; `PIANO` has no near
  name, `synth_pd` → `synth_pad`.
- src/mgl/fixits.cpp:87-91 `hintSuggestion` needs the hint to start `did you mean ` and end with `?` (so the near-name
  hint must stay exact); :576-580 the bad_enum fix takes `quoted(d.message, 0)` and `nearestName(w, enumWords(d.hint))`,
  both case-insensitive, and `replaceWord` (:104-145) finds the word with `findWord(..., icase = true)` — an uppercase
  quote keeps working.
- src/mgl/diagnostic.cpp:34-73 texts are sanitized to 1,024 bytes; the instrument list fits.
- tests/unit/test_mgl_arrangement.cpp:325 compares `hint` exactly for cases with a `hint` field;
  tests/fixtures/mgl/arrangement/cases.json:2 expects `did you mean electric_bass?` (stays true).
- resources/mgl/diagnostics.json holds one message template per code from the census seeds (src/mgl/diagnostic_census.cpp:79
  seeds `VOICING WIDE`, so the bad_enum template is `unknown voicing 'wide'` today and becomes `'WIDE'`);
  `governance.r6_mgl_diag_registry_fresh` compares it with the source and is regenerated with
  `mg_core_tests r6_mgl_diag_registry_fresh ROOT --write`.
- Pinned elsewhere: tests/r6/mgl/fixits/results.json and tests/r6/mgl/diagnostics/locator-baseline.json name the codes
  (rerun `core.r6_mgl_fixits*`, `core.r6_mgl_diag_locators`).

## Design

1. **Word as written** (FR-002): in `enumOf` and the development branch, quote `t_[p_ - 1].text` instead of the lowered
   value; the comparison with the allowed list stays on the lowered value.
2. **Instrument list** (FR-001, FR-003): build the no-near hint as `"instruments: " + join(instrumentNames(), ", ")`;
   keep `"did you mean " + *near + "?"` when `near` exists.
3. Codes, severities, paths, locations, exit codes unchanged (FR-004).

## Tests

- New `mgl.refused_word_shows_values` (tests/mgl/refused_word_values_check.cpp, mg_core): six enum plans (one wrong
  uppercase word each), one role plan, one far-instrument plan and one near-instrument plan. For each diagnostic it
  checks: the message quotes the word as written (role lower case), the code, a non-empty hint, and that every accepted
  value appears in the hint (accepted values from the same lists: the parser's enum hints, `roleName`, `instrumentNames`
  via `theory::instruments()`); the near case hint equals `did you mean synth_pad?` and `attachFixes` offers the
  replacement. Its planted lines (US3) must be rejected by the same checker. Prints `refused_word_values_check: OK`.
- Rerun: `test_mgl_arrangement`, `core.r6_mgl_fixits`, `core.r6_mgl_fixits_no_new_errors`, `core.r6_mgl_diag_quality`,
  `core.r6_mgl_diag_locators`, `unit.r6_mcp_validate_matches_cli`.

## Constitution Check

- I: C++/CMake. II: Qt-free, offline, deterministic. III/IV: no engine or MIDI change. V: one test with two planted
  lines. VI: no metric row, no CHART change. VII: no copied music. MGL: no grammar change; no prompt template change.
  All pass.

## Project Structure

```text
src/mgl/parser.cpp                       # enumOf + development message quote the token text
src/mgl/arrangement.cpp                  # instrument hint list
resources/mgl/diagnostics.json           # regenerated (bad_enum template)
tests/mgl/refused_word_values_check.cpp  # new
tests/mgl/CMakeLists.txt                 # registration
```

## Complexity Tracking

None. About 2 h; no split.
