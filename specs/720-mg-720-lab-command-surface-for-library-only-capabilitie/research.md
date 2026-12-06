# Research: Lab command surface (MG-720, R6-011)

## R1 Facade location and name
- Decision: `include/midigenesis/evolution/lab_commands.h` / `src/evolution/lab_commands.cpp`, namespace `mg::labcmd`,
  in mg_core.
- Rationale: the capabilities live in mg_core (evolution, analysis, orchestration, workspace); a Qt-free facade lets
  the result JSON be built and tested without the CLI and keeps the studio row thin.
- Alternatives: all logic in `src/cli/studio_lab.cpp` (rejected: harder to reuse from MCP later); `evolution/lab.h`
  (rejected: the name exists, namespace `mg::lab`, MG-188 lab).

## R2 P-text / P-hint equal to `midigenesis generate`
- Decision: replicate `requestFrom` of `src/cli/main.cpp` for the options used (`--prompt`, `--seed`, `--tempo`,
  `--preset`): `planWithFallback(nullptr, prompt, 1, seed)` -> `requestFromPlan` -> preset override (sections, roles,
  strategy cleared; genre-profile metre) -> tempo override -> `seed` -> `composeSong` -> SMF V3.
- Rationale: the CLI test compares bytes with the real `midigenesis generate` executable, so any divergence fails.
- Alternatives: moving `requestFrom` into mg_core (rejected: touches the CLI main of another feature's scope).

## R3 A0-A3 constraint set
- Decision: `bench::constraintsForPrompt` (the benchmark's existing `constraintsFor`, exposed unchanged): Round 1 key
  and tempo grammars, round-2 genre, hints applied as in the MG-286 cells.
- Rationale: A0 must reproduce the recorded MG-286 A0 cells (`--replay`); the current grammar would drift by design.

## R4 Replay fixture
- Decision: a committed report-shaped template (`tests/cli/studio/lab/fixtures/mg286-report-template.json`) with two
  A0 cells; the test fills one cell with the sha256 that `lab arm --arm A0` prints on the build (expected `match`) and
  keeps a fixed all-zero sha256 in the other (expected `drift`); a third run names a missing report
  (`not_available`).
- Rationale: the real report is local evidence and not committed; a committed engine hash would need a pins rule and
  break on every engine change. Prompts come from `--prompts` (the committed tuning set).

## R5 Detect motif source
- Decision: `--labels FILE` (a planted-label document, motif = `source.notes`) or `--motif-track N --motif-bar B
  --motif-bars K` (top-voice notes of that window). Song by `--song F` (the spec's lead decision instead of a revision).
- Rationale: E04/E31 detect planted copies (labels at hand); a window covers unlabelled songs.

## R6 Rank objectives
- Decision: default objectives = `bench::fitnessMetrics()` (the conformance metrics of the default offline critic
  set), sense `more`, weight 1; `--objectives id[:more|less][:weight],...` overrides.
- Rationale: the same metrics the MG-286 refinement optimises; explicit and printed in the result.

## R7 Retry runner
- Decision: the `mg.mock_script` v1 file of `studio provider select mock:` (authored replies + optional fault schedule)
  drives `ScriptedModelProvider` + `FaultInjectionProvider`; `runWithRetryPolicy` over an in-memory store with one
  session and task; only deterministic fields printed (no attempt ids, no times).
- Rationale: the existing offline fault-injection provider; no real provider can be built by this command.

## R8 Exit codes
- Decision: name validation (arm, transform, detector, ranker, QD method, loop mode, levels, numbers) in the CLI row ->
  2; file read -> 3; facade `lab.*` errors and library errors -> 5 with the library code in the message.
