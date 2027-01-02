# Implementation Plan: A metre written in words is read, or the person is told (MG-4310)

**Branch**: set by the lead | **Date**: 2026-12-23, updated 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

`statedMeterInPrompt` learns a small table of words under reading 4 and names what it can't read. `localBrief` calls it instead of
its own loop, so there is one rule. MG-5030 joins: under reading 4 a fraction with the upper number 1 is a metre only before "time",
"metre", "meter" or "signature". Both Writes ask one function whether the brief is ready.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: none new; mg_core only
**Storage**: the brief's `reading` field may be 4; mg.brief/1 unchanged
**Testing**: one standalone check with five CTest entries, one CLI test over the three real commands (and its planted run), one window test
**Target Platform**: Windows x64 of record; Linux and macOS
**Constraints**: readings 1 to 3 keep every result; no regular expressions (plain word scan)
**Scale/Scope**: one table ([contracts/words.md](contracts/words.md)), one scan, one reader for four routes

## Constitution Check

- Replay: stored requests keep their reading. Pass.
- No silent change: an unread metre is named on both routes. Pass.
- V: every criterion has a planted fault. Pass.

## Project Structure

```text
include/midigenesis/ai/ai.h     RequestReading::MetreWords = 4, kNewestRequestReading, statedMeterInPrompt(prompt, reading)
src/ai/metre_words.h, .cpp      the words, the scan (a fraction, a count, a clause), the refusal, the rule for the upper number 1
src/ai/ai.cpp                   statedMeterInPrompt uses them under reading 4 and writes the lines; "not a waltz" asks for no style;
                                leastReadingLikeNewest; the differences that a reading note names
src/ai/brief.cpp, brief.h       localBrief: the shared reader; an unresolved row "metre_map" from its line; readyToWrite, asked by
                                offlineRequest and by src/orchestration/sentence_song.cpp prepareWrite
src/composer/brief.cpp          meterFromText passes the reading; markNewBrief stores 4 only when 3 reads differently; the reading note
                                names a waltz that the plan leaves out; a set metre field answers the line
src/gui/brief_editor.cpp        typing the shown metre closes the open row
src/cli/main.cpp                "meter not read from the text" instead of "meter not stated"
src/mcp/tools/evaluation_tools.cpp   `reading` accepts 4 (the tool list changes: tests/fixtures/mcp/interop/tools.catalog.txt)
tests/core_standalone/mg4310_metre_words_check.cpp, tests/cli/metre_words.cmake, tests/gui/test_proof_e_gui.cpp
docs/cli/README.md, docs/mcp/README.md, docs/guides/quickstart.md
```

**Structure Decision**: the entry stays in ai.cpp, where the rule for fractions and note values is; the word scan has its own file.

## Other work in the same files

MG-4299 (preview, src/composer and generate), MG-4022 (`localBrief`). MG-4299 first or after: no shared lines.
MG-4937, MG-4878 and MG-4803 also change src/gui/brief_editor.cpp, in other functions.

## Golden songs

The prompts of the golden songs and the stored brief files were searched for the new words on 2026-12-26: the songs are MGL plans, and the
brief files that hold such words ("six-eight time", "three beats to the bar", "waltz time") have no reading number, so they are read as
before. No golden song changes. One golden line does: `evaluate.adherence` in the tool list, because its `reading` accepts 4.

## Results

Built and on main. In gate 42 (run 20270101T234137Z at 994a631da9) the tests of the feature passed: `core.metre_words_read`, `_named`, `_write`,
`_stored`, `cli.metre_words`, `cli.metre_words_planted`, `test_proof_e_gui`.

The places that spec.md describes under "What happens today" were `localBrief` (src/ai/brief.cpp:451-458) and `statedMeterInPrompt`
(src/ai/ai.cpp:944-986), both at 420db9ac30.

Planted faults (T017): run on 2026-12-26 on the branch fix/closeout-4256-4310 (MidiGenesis-tmp/closeout-4256/logs, group-1.log and group-2.log; read in
closeout/reads-low-14.md, section D). `core.metre_words_read`, `_named`, `_write`, `_stored` and `test_proof_e_gui` turned red with the expected
lines. Two limits: the faults shared a build, so "exactly this test red" (SC-001) was not shown, and the red of `cli.metre_words` proves nothing,
because its own call with 4 bars was refused in the clean run too; the call asks for 16 bars since then and passes. By decision 494 (2026-12-31)
faults must be planted only for money, keys, consent, privacy and lost work. A metre in words is none of these, so the ordinary tests are enough
and no further fault is run.

T018: every test of its pattern that belongs to the gate passed there; tests with the labels `full` and `history` run in CI, not in the gate.

## Complexity Tracking

None.
