# Implementation Plan: E35 schema fuzz rejection census

**Branch**: `feat/mg-783-812-experiment-prebuild2` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E35 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E35 --bin-root
<main>/out/r6-evidence/<commit>`, outside ctest): a new registered analysis scripts/experiments/e35/analysis.py reads
the audited tool census (`studio toolsafety audit`), runs `studio toolsafety fuzz --tools all --per-tool 200 --seed
20261203` once (both paths, the MG-698 independent oracle labels every input), and turns the `mg.toolsafety.fuzz` v1
report into the false-accept census: overall rate with Wilson 95% interval (upper bound reported; rule of three beside
it at zero), false-reject rate, per class and per path tables, path disagreements, counterexamples, coverage of the
audited tools and the check verdict. Pre-built before MG-769: the test drives the analysis on a simulated studio CLI
with planted reports and dry-runs the real entry on a planted root with the slot binaries at a reduced per-tool budget
(never of record).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`ctx.studio`, `ctx.exclude`, `ctx.seeds`); stats.py `wilson`;
`studio toolsafety audit` (R6-113 census), `studio toolsafety fuzz` (MG-698)
**Storage**: results/E-35/ (result.md, per-class.json, counterexamples.json, coverage.json, deviations.md)
**Testing**: `research.r6_e35` (tests/r6/e35/test_e35.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: registered run: one fuzz call (98 tool schemas x 2 paths x 200 inputs, in process); the dry
run uses a reduced per-tool budget and finishes in seconds
**Constraints**: no src/ change; offline; no process/socket module in the analysis
**Scale/Scope**: about 150 lines of analysis, 180 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and
  tests: PASS.
- No fabricated evidence: PASS (dry runs never of record; run of record open until MG-769; method notes for the
  oracle language, typed-error coverage and MG-199 baseline).

## Registered analysis (copied unchanged from E35, entry sha256 `225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54`)

- **Primary metric**: False-accept rate: share of oracle-invalid inputs whose handler executes, overall, Wilson 95%
  upper bound.
- **Secondary metrics**: False-reject rate on oracle-valid inputs; per mutant class rates; typed-error coverage;
  crashes and timeouts; path disagreements (MCP vs tool loop); shrunk minimal counterexamples; MG-199 baseline rates.
- **Analysis plan**: Wilson intervals over the generator sample; per-class and per-path tables; no hypothesis test.
  Weight by_construction: a verification of the product's validator, reported as a check, never counted as claim
  support.
- **Methods**: wilson_ci, rule_of_three. **Fallback**: descriptive.
- **Support predicate**: check passes when false accepts == 0, crashes == 0 and no extra field is silently dropped
  (by_construction; never moves a claim).
- **Stopping rule**: Fixed generation budget; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded;
  every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.

Cited from the entry (not restated): design, units (every audited tool x 200 inputs x 2 paths, seed 20261203), seeds
and pinning, falsifier, Back-to-the-paper fields.

## Project Structure

```text
scripts/experiments/e35/analysis.py     registered analysis (new); DEVIATIONS: oracle language, typed errors, MG-199
scripts/experiments/README.md           E35 row
tests/r6/e35/test_e35.py                research.r6_e35 (new)
tests/r6/experiments.cmake, tests/r6/end_user_paths/honesty-reasons.json, tools/repo_check/checks/no_python_tooling.cpp
```

## Design

1. `studio toolsafety audit`: census tool names (`result.tools[].name`); a failed call -> `not_estimable`.
2. `studio toolsafety fuzz --tools all --per-tool PER_TOOL --seed <ctx.seeds[0]>` (PER_TOOL = 200): timeout ->
   exclusion, `not_estimable`; exit 1 or abnormal termination (no envelope) -> exclusion and `contrary` (crash);
   exit 2/5 or a report of another format -> `not_estimable`.
3. Name matching: `norm(n) = n.split("#")[0].replace("_", ".")` on both sides; exposure per audited tool: MCP when a host other than `in_app` serves it, in-app when `in_app` is a host or a role has it; coverage row per audited tool with
   `mcp`/`in_app` presence; a tool missing on either path -> incomplete census.
4. Totals over tools x classes x paths: generated, oracle_valid, invalid = generated - oracle_valid, accepted,
   false_pass, false_reject; Wilson 95% (stats.wilson) for false_pass/invalid and false_reject/oracle_valid; rule of
   three 3/invalid at zero false passes; per class and per path the same, `no units` rows null.
5. Path disagreements: matched tool and class present on both paths with equal generated and oracle_valid but
   different accepted. Counterexamples: report `disagreements` (tool, path, class, oracle, accepted, input, shrunk).
6. Verdict: crash or false_pass > 0 or extra_field false_pass > 0 -> `contrary` (named); incomplete -> `not_estimable`;
   else `support`. Primary: estimate = false-accept rate, interval (Wilson 95%), upper bound, false passes, n invalid,
   rule_of_three, mde "not_applicable: verification check (by_construction)". typed_errors and mg199_baseline
   `not_estimable` with reasons.

## Known issues

- The entry names an "independent Python oracle"; the MG-698 oracle is C++ inside the studio build, written from the
  schema keywords only and self-tested (method note).
- Typed-error coverage and the MG-199 baseline are not reported by a studio command (`not_estimable`, method notes).
- Dev dry run on the slot build (2026-12-06): `song.propose_change` (in-app, candidate_write, 13 roles) is in the census
  but not in the fuzz report, so the census is incomplete and the registered run would end `not_estimable` unless the
  fuzz command covers it; reported to the lead as a follow-up (product scope, not this feature), never hidden.
- Tool names differ across paths (`song.notes` / `song_notes`, `#2` second schemas); matched by the normalisation rule.

## Complexity Tracking

None.
