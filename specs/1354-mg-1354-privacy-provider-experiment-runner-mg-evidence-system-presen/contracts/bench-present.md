# Contract: `mg_evidence bench-present` and the bench row's `replayed_requests` (MG-1354)

## mg_evidence bench-present

`mg_evidence bench-present --run DIR [--json]`

- Reads `DIR/result.json` and `DIR/cells.jsonl` only. `refusedPath` is applied to DIR first (sealed paths: exit 7
  `evidence.refusal.*`).
- Refusals (exit 7, nothing printed but the error): `evidence.bench_present.not_bench` (summary `command` is not
  `bench`), `.summary` (summary not a JSON object, or `provider`/`model` not text), `.row` (a line that is not a JSON
  object, lacks `arm`/`prompt`/`seed`/`requests`/`usd`, has a bad `replayed_requests`, or the file lacks a final line
  break), `.duplicate_cell` (one `arm|prompt|seed` twice, naming the key).
- Unreadable file: exit 3 `evidence.io.read`. Unknown or missing option: exit 2.
- Output: the `mg.evidence.bench_present/1` report (data-model.md) with `--json`; text otherwise:

```text
bench present: <provider> <requested_model> cells <n> (replayed <r>, replay unknown <u>)
usd total <x.xxxxxx> (replayed excluded <y.xxxxxx>); charged per wire log <z.xxxxxx|unknown>
model label <label>; model verified: no; cells with a different served model <d>
```

- Starts no program, reads no environment variable or credential, opens no connection.

## Bench row field (mg_real_run bench, tests/tools/real_validation.cpp)

Each row written to `cells.jsonl` gains `"replayed_requests": N`, N = saved answers the checkpoint served while this
cell ran in this process (0 without `--checkpoint`). The A4 rows (no requests) carry 0. No other row field, the
`result.json` summary, the resume rule or any exit code changes.
