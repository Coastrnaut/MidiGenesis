# Implementation Plan: A batch stops when a reply shows a wrong login or an unknown fault (MG-5006)

**Branch**: `fix/mg-4858-refused-limits` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

`classify()` in the factory runner gives every failure that no rule names the effect "go on". That last line is turned round: a short list of failures of one song goes on, everything else stops
the batch. The text of the answer is kept, and one branch of the runner writes the message.

## Technical Context

**Language/Version**: C++20, src/ai/factory/factory_run.cpp (Qt-free).
**Primary Dependencies**: none new.
**Storage**: the attempt's record gets one new optional key, see data-model.md.
**Testing**: core check `factory_run_check` with planted answers; `cli.factory_hold_before_start` with the stand-in for Claude Code; plants outside the repository.
**Constraints**: never the real `claude`; no request text, plan hash or song changes; the stream reader (`claude_cli_stream.cpp`) stays as it is.

## Constitution Check

- II, local-first and spending rules: fewer paid calls, never more. PASS.
- Qt-free core: standard library only. PASS.
- VII, privacy: the message names no key and no account. PASS.

After the design: unchanged, PASS.

## Design

1. `sessionFault(code)`: the two codes of ruling 360. `oneSongFailure(code)`: the codes after which the next song may well succeed. The kinds refusal, malformed and timeout are decided
   before, by kind.
2. The last lines of `classify()`: `oneSongFailure` goes on as today; everything else is class "other", state "failed", effect "stop".
3. Right after the send: when the route's own record of the output names a session fault and the call ended with another code, the session fault becomes the failure, with the other code in its
   text. Offline and "Local only" keep theirs. A session fault also comes before the rule for safety stops.
4. The texts of the answer are stored as for a usage limit (`reply-N.txt`) and named in `stopped_text`.
5. One branch for class "other" in the block that turns an effect into a halt, before `cli.network`, after the checks of the program.

## Same place, other ids

MG-4852 (its Stop codes come before both new lines), MG-4573 and MG-1228 (other lines of `classify()`), MG-4858 (this builds on it).

## Project Structure

```text
src/ai/factory/factory_run.cpp
tests/core_standalone/factory_run_check.cpp, factory_drills_check.cpp, factory_cells_check.cpp
tests/cli/factory/test_factory_hold_before_start.cpp
docs/cli/README.md
```
