# Implementation Plan: MG-1360 Bounded local reasoning: complete plans, split usage and an honest limit reason

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1360-mg-1360-privacy-provider-provider-keys-and-connection-system-guard/spec.md`

## Summary

The comparative benchmark's local plan arms (`local-llm`, `local-llm-tools`) gain an optional reasoning setting carried
in `RealArmBudget` and sent as `StructuredRequest::reasoning` (the local adapter already maps "off" to
`enable_thinking=false` and other values to `reasoning_effort`, src/qt/llm.cpp:546-548, MG-625). For a run with a setting,
each cell records the setting, its usage split (visible and reasoning tokens, "not_reported" or "inconsistent"), a typed
limit reason and an empty-arrangement flag. A new Qt-free pair function joins an "off" report with a bounded report of
the same arm, briefs and seeds; a studio command `bench reasoning-pair` prints it. Nothing changes for runs without a
setting, so old reports read and rewrite byte for byte.

Planned as one feature of about 3 h; no split.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core only for the benchmark and the pair function; the studio CLI for the command; the developer
tool tests/tools/real_validation.cpp for the `--reasoning` flag

**Storage**: the existing benchmark report JSON (`reportToJson` / `reportFromJson`)

**Testing**: CTest; a core test program in tests/evolution/ with a scripted mock provider (`allowMock`), a CLI check for the
studio command

**Target Platform**: Windows x64 (record); Linux and macOS builds unaffected

**Project Type**: desktop app plus CLI; this change is core plus CLI

**Performance Goals**: none new (the pair report is a join over at most a few hundred cells)

**Constraints**: Qt-free core; no provider call or outbound connection in tests; mocks never count as results; no metric
registry row (decision 325)

**Scale/Scope**: about 3 h

## Code facts (read on main at the branch head)

- `include/midigenesis/evolution/comparative_benchmark.h:169-197`: `RealArmMode`, `RealArm` (`provider` "local" or
  "claude"), `RealArmBudget {maxTokens, maxRepairs, maxToolIterations, allowMock}`, `validateRealBudget`
  (bench.bad_config), `generateRealArm(arm, prompt, seed, config, budget, provider, cell, mglOut)`.
- Same header lines 95-125: `Cell` with `reasoningTokens`, `usageComplete`, `stopReasons`, `turns`, `flags`.
- `src/evolution/comparative_benchmark.cpp:375-392`: `CellCounter::send` sums usage per response and pushes the raw stop
  reason (or the failure code) to `stopReasons`; `usageComplete` goes false when a response did not report usage.
- Same file 568-580: the request is built once (`req.maxTokens = b.maxTokens`); the DirectMgl loop treats
  `response.truncated` as a turn that can be repaired.
- Same file 876-885 and 1118: the cell keys `reasoning_tokens`, `usage_complete`, `stop_reasons` written and read.
- `include/midigenesis/ai/provider.h:114-130`: `TokenUsage::reasoningTokens` (already included in `outputTokens`) and
  `reasoningReported` (MG-1293: true only when the server gave a breakdown; in memory only).
- `src/ai/provider/resilience.cpp:149-176` `normalizeResponse`: an answer with stop `MaxTokens`, blank text and no tool
  calls becomes failure `response.truncated`; the message names reasoning only when `reasoningReported`.
- `include/midigenesis/ai/provider.h:86`: `StructuredRequest::reasoning` (string).
- `tests/tools/real_validation.cpp:6539-6551`: `--effort` is refused for a non-Claude provider; the bench mode builds the
  real chains.
- `src/cli/studio/studio_commands.cpp:232`: `addBenchCommand(r)`; `bench run` is the performance benchmark
  (src/cli/studio/studio_bench.cpp:886), so the new command is a separate row `bench reasoning-pair`.
- `tests/evolution/CMakeLists.txt`: the per-area list holding `core.bench_cell_turn_diagnostics` and
  `core.bench_turns_full_diagnostics` (scripted mocks, PASS_REGULAR_EXPRESSION "...: OK").

## Design

1. **Setting** (`RealArmBudget::reasoning`, string, "" = absent). `validateRealBudget` accepts "", off, low, medium,
   high, else bench.bad_config. `generateRealArm` refuses a non-empty setting on a Claude arm with
   `bench.reasoning_local_only` before any send; for a local arm it sets `req.reasoning` and `cell.reasoningSetting`.
2. **Per-cell record** (only when `cell.reasoningSetting` is non-empty): `CellCounter::send` also tracks
   `allReasoningReported` (every counted response had `usage.reasoningReported`) and the last counted response's limit
   class. After the cell ends:
   - usage split: `reported` when every response reported usage and a breakdown, with `visible = outputTokens -
     reasoningTokens`; `inconsistent` when any response had reasoning greater than output; else `not_reported`;
   - limit reason from the response that ended the cell: `none` when it did not stop on the output limit; when it did
     (raw stop `max_tokens` / `length`, or failure `response.truncated`): `output` if it holds visible text or a tool
     call, else `reasoning` if that response reported a breakdown, else `unknown`;
   - `emptyArrangement`: the compiled song has no note in any track (status stays "ok").
3. **Report**: cell keys `reasoning_setting`, `usage_split` {state, visible, reasoning}, `limit_reason`,
   `empty_arrangement` written only when the setting is set; `reportFromJson` reads them when present. A cell without
   `reasoning_setting` keeps today's keys, so an old report reads and rewrites unchanged.
4. **Pair** (new `include/midigenesis/evolution/reasoning_pair.h`, `src/evolution/reasoning_pair.cpp`, mg_core):
   `Result<Json> reasoningPairReport(const BenchReport& off, const BenchReport& bounded, const std::string& arm)`.
   Errors: `bench.pair_arm` (arm not a local real arm, or absent from a report), `bench.pair_setting` (the off side's
   cells are not all "off", the bounded side's not all one of low/medium/high, or a cell has no recorded setting:
   "reasoning setting not recorded"), `bench.pair_mismatch` (the brief-seed sets differ; names the first differing
   brief and seed). Output schema `mg.bench.reasoning_pair/1`: rows sorted by brief then seed, each with both sides'
   `complete` (status ok and not empty), `empty_arrangement`, last stop reason, limit reason, usage split; totals of
   complete plans and of each limit reason per side.
5. **Studio command** `bench reasoning-pair --off FILE --bounded FILE --arm ARM [--json]` (new
   `src/cli/studio/studio_bench_pair.cpp`, registered beside `addBenchCommand`). Reads two report files, writes nothing,
   sends nothing. Exits 0 ok, 2 usage, 3 io, 4 refused (any bench.pair_* code).
6. **Developer tool**: `real_validation bench --reasoning off|low|medium|high` for provider local only (refused for
   claude, mirroring `--effort`), passed into `RealArmBudget::reasoning`. A real run is the owner's or research's choice;
   tests never run it.

## Constitution Check

| Principle | Status |
|-----------|--------|
| Qt-free core (mg_core never links Qt) | PASS: the setting, cell fields and pair function are in mg_core; only the CLI and the developer tool are outside |
| Offline default, no silent fallback or switch | PASS: no new provider path; the setting is sent only to the local arm the run chose; a Claude arm is refused, never switched |
| Mocks never count as real models | PASS: tests use scripted mocks with `allowMock`; mock cells stay marked |
| No spend in tests | PASS: no provider call, zero outbound connections |
| Stored data replays unchanged | PASS: new keys only for runs with a setting; old reports byte-identical |
| No metric registry rows, CHART untouched | PASS: counts and labels in the benchmark report only |
| Spec Kit workflow | PASS: this folder |

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/evolution/comparative_benchmark.h   # RealArmBudget::reasoning, Cell fields
include/midigenesis/evolution/reasoning_pair.h          # new
src/evolution/comparative_benchmark.cpp                 # CellCounter tracking, limit reason, report keys
src/evolution/reasoning_pair.cpp                        # new
src/cli/studio/studio_bench_pair.cpp                    # new command
src/cli/studio/studio_commands.cpp                      # registration
tests/tools/real_validation.cpp                         # --reasoning flag
tests/evolution/reasoning_pair_check.cpp                # new core test (scripted mock)
tests/evolution/CMakeLists.txt                          # registration
tests/cli/bench/reasoning_pair_cli.cmake                # CLI check
tests/cli/CMakeLists.txt                                # registration
```

**Structure Decision**: core plus CLI, in the existing benchmark and studio CLI layout.

## Complexity Tracking

None.
