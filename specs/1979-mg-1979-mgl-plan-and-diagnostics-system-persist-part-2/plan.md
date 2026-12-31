# Implementation Plan: CRLF and LF MGL files compile to the same song (MG-1979)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The work is mainly a proof, plus one known fix. A new Qt-free test program `mgl.crlf_compile_equal` takes LF fixtures,
makes CRLF, CR-only and mixed forms at run time, and compares the compiled song (composition digest and MIDI bytes), the
formatted text, and every diagnostic (code, severity, message, line, column) and offered fix. Reading the code shows one
place that disagrees with the lexer: `lineStart`/`lineEnd` in src/mgl/fixits.cpp count only `\n`, so on CR-only files a
fix lands on the wrong line, and fixes that add a line insert `\n` into CRLF files. Those two helpers are changed to count
line breaks like the lexer and to use the file's line ending for inserted lines. Any further difference the test finds
is fixed in the reader that leaks the carriage return, never by rewriting stored text.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (src/mgl, src/analysis for `compositionSha256`, src/midi for `writeSmf`)
**Storage**: none changed
**Testing**: CTest `mgl.crlf_compile_equal` (core program, no network)
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: desktop app with Qt-free core
**Constraints**: LF outputs byte-identical; no grammar change; no new diagnostic code; no stored-text rewrite
**Scale/Scope**: about 2 h

## Real code read

- src/mgl/lexer.cpp:74-75 `advance` counts `\n` and a `\r` not followed by `\n` as line breaks; lines 117-118 (the
  location helper) do the same and never count `\r` as a column; line 127 treats `\r` as whitespace; line 130 ends a
  comment at `\r` or `\n`; line 325 ends an unterminated string at either. Strings cannot span lines, so no CR can enter
  a string value.
- src/mgl/fixits.cpp:47-58 `lineStart` (counts only `\n`) and `lineEnd` (`find('\n')`, so on CRLF the returned end
  includes the `\r`); `fixUnclosed` (line 288) and `fixMissingHeader` (line 308) insert `"}\n"`, `"\n}"` and `"MGL 1\n"`.
- src/mgl/parser.cpp:1584 skips `\r` as leading whitespace (JSON/text detection), so `parseAny` picks the same reader.
- src/orchestration/llm_song_plan.cpp:483 `extractMgl` finds fences and the header line with `find('\n')`; a CRLF reply
  leaves `\r` at line ends, which the lexer accepts; the stored text keeps its bytes (FR-007), so no change there, only a
  test case.
- include/midigenesis/analysis/transform_suite.h:53 `compositionSha256(const Composition&)` gives the song digest;
  include/midigenesis/midi/smf.h:73 `writeSmf` gives MIDI bytes; include/midigenesis/mgl/format.h:29 `formatText`.
- .gitattributes has no rule for tests/fixtures/mgl (only `examples/*.mgl -text`), so the test makes the non-LF forms
  in memory instead of committing CRLF files.
- Corpus: tests/fixtures/mgl/compile, valid, lint and tests/r6/mgl/versions/docs (the version corpus, MG-3763; tests/r6/mgl/versions-v3/manifest.json lists it).

## Constitution Check

- Qt-free core: test and changes in mg_core only. PASS
- Stored projects and songs replay unchanged: LF behaviour byte-identical; no stored text rewritten. PASS
- No grammar change, no new code, no metric row, no CHART change. PASS
- No provider calls (the AI-reply case calls `extractMgl` on a fixed string). PASS

## Project Structure

```text
src/mgl/fixits.cpp                          lineStart/lineEnd count CRLF, LF and lone CR; inserted lines use the file's ending
tests/core_standalone/mgl_crlf_compile_equal_check.cpp   new
tests/mgl/CMakeLists.txt                    register mgl.crlf_compile_equal
tests/fixtures/mgl/mg1979/                  planted-diagnostic plans (LF)
tests/r6/end_user_paths/honesty-reasons.json   honesty entry
```

## Complexity Tracking

None.
