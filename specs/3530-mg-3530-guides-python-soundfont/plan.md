# Implementation Plan: Guides: Python in troubleshooting and SoundFont limits (MG-3530)

**Branch**: `feat/mg-3529-3533-docs` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

(1) Reword the Python item of `docs/guides/troubleshooting.md` "Build and test problems" in both copies (short part and
reference part) so it is addressed to people who build from source, says the studio needs no Python and calls the
checks optional. (2) Add the CMake-script documentation check `docs.soundfont_limits`
(`tests/docs/soundfont_limits/soundfont_limits.cmake`, the pattern of `docs.bench_field_name`): it reads
`kMaxSoundFontBytes = 1ull << N` and `kMinFluidMajor = M` from `include/midigenesis/export/fluidsynth.h`, requires
N >= 30 (a whole number of GiB, 2^(N-30)), and requires the professional guide's fallback paragraph to say
"over <G> GiB" and "older than <M>.0" with no other "over ... GiB" or "older than ..." figure in it. Planted cases run
in the same script: guide with another size, another version, no size statement; header with another size and another
version. Registered from `tests/repo_check/CMakeLists.txt` and listed in `MG_GATE_DOCS` (`tests/gate_scope.cmake`).

## Technical Context

**Language/Version**: Markdown; CMake 3.25 script mode
**Primary Dependencies**: none (no build target; the test runs `cmake -P`)
**Storage**: planted copies under the build folder (`<build>/docs/soundfont_limits`)
**Testing**: `docs.soundfont_limits` (new), `docs.jargon_check`, `docs.guide_audit_facts` (reads troubleshooting.md)
**Target Platform**: Windows of record; the script is platform-neutral
**Project Type**: documentation plus a repository check
**Performance Goals**: under 5 s (TIMEOUT 60 like the sibling check)
**Constraints**: no product code change; no Python; no new tracked docs file
**Scale/Scope**: 2 guide edits, 1 check script, 2 CMake lines, 1 gate-list word

## Constitution Check

- Tooling in C++/CMake (CLAUDE.md, cpp-first): the check is a CMake script. Pass.
- V (honest verification): planted cases prove the check rejects drift; it states what it compared. Pass.
- VI (no unsupported claims): the guide's numbers become checked facts. Pass.
- No PASS_REGULAR_EXPRESSION, so no honesty-reasons entry is needed; the `tests/` prefix row of
  `tests/governance/repo_structure/loc-classes.tsv` covers the new file. Pass.
- Docs cap: no new docs file. Pass.

## Project Structure

```text
docs/guides/troubleshooting.md                         # two copies of the Python item
tests/docs/soundfont_limits/soundfont_limits.cmake     # new check (registration + script mode)
tests/repo_check/CMakeLists.txt                        # include the new check
tests/gate_scope.cmake                                 # MG_GATE_DOCS gains soundfont_limits
```

No data model or contract beyond the two limits named in spec Key Entities.

## Phase 0 and 1

See [research.md](research.md) and [quickstart.md](quickstart.md).
