# Contract: `studio bench reasoning-pair`

```
studio bench reasoning-pair --off FILE --bounded FILE --arm local-llm|local-llm-tools [--json]
```

- Reads two benchmark reports (reportToJson format). Writes nothing, sends nothing, needs no song.
- Exit 0: pair report printed (text table, or JSON `mg.bench.reasoning_pair/1` with --json).
- Exit 2: usage (a missing option, an unknown option).
- Exit 3: io (a file missing or unreadable, JSON that does not parse, `bench.bad_report`).
- Exit 4: refused, with the code:
  - `bench.pair_arm`: the arm is not a local real arm, or a report has no cell of it;
  - `bench.pair_setting`: the off side is not all "off", the bounded side is not all one of low|medium|high, or a cell
    has no recorded setting ("reasoning setting not recorded");
  - `bench.pair_mismatch`: the brief-seed sets differ (first difference named as `prompt <id> seed <n>`).

## Core

`Result<Json> mg::bench::reasoningPairReport(const BenchReport& off, const BenchReport& bounded, const std::string& arm)`
— the same codes, Qt-free.

## Benchmark run

- `RealArmBudget::reasoning`; `generateRealArm` refuses a setting on a Claude arm with `bench.reasoning_local_only`
  before any send.
- `real_validation bench --reasoning off|low|medium|high` (provider local only; `usage:` refusal for claude, exit 2).
