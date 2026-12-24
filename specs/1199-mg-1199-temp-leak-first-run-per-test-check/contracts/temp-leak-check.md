# Contract: governance.temp_leak, governance.temp_leak_extended, governance.temp_leak_selftest

## Registration

| Test | Labels | Order / fixtures | Pass |
|---|---|---|---|
| governance.temp_leak | governance (tier_gate) | DEPENDS on the 17 default subjects; FIXTURES_REQUIRED of the subjects' own fixtures (re-run path); RESOURCE_LOCK temp_leak_<subject> kept | `temp_leak: OK` |
| governance.temp_leak_extended | governance, tier_extended | DEPENDS research.r6_e51; FIXTURES_REQUIRED r7_oracle_runner; RESOURCE_LOCK temp_leak_research.r6_e51 | `temp_leak: OK` |
| governance.temp_leak_selftest | governance (tier_gate) | none | `temp_leak_selftest: OK` |

Each subject: ENVIRONMENT gains `TEMP`, `TMP`, `TMPDIR` = `<build>/test-temp/lNN` (NN its place in the default list;
`e01` for research.r6_e51; recorded in `<build>/temp-leak/<subject>.root`) unless it already sets TEMP;
FIXTURES_REQUIRED gains `mg_test_temp`; the command is wrapped by the stamp runner (original command and arguments
kept, output and exact exit code passed through); name, labels, timeout and pass expression unchanged.

Stamp `<build>/temp-leak/<name>.ran` (text, one `key=value` per line): `run_id`, `start_utc`, `end_utc`, `exit`, `pass` (`yes`/`no`: the registered pass expression matched the output, or
exit 0 when the subject has none).
Marker `<build>/temp-leak/invocation.start`: `run_id`, `start_utc`.

## Output lines (in order)

```text
temp_leak: start (tests <regex>)
[first] <name> (0 leftovers)              | [first] <name> LEAK: <n> leftovers
[run ] <name> ... [ ok ] <name> (<s> s)    (re-run path, as today)
[FAIL] <name>: cannot judge (<reason>)
LEFT <name>/<relative path>
temp_leak: <n> tests; first-run <a>, re-run <b>; leftovers <c>
temp_leak: OK (...)  |  CMake Error ... temp_leak: FAILED (...)
```

MG_KEEP_TEMP=1: `temp_leak: OK (skipped)` as today.
