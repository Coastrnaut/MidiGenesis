# Contract: realise_offline_check (MG-1294)

CTest: `backlog.cap_0008.ac01_realise_score_offline_without_provid`
Program: `mg_qt_tests realise_offline_check <repo-root> <work-dir>`; one run executes every mode in order.
Environment: `MG_NO_LIVE_CALLS=1`, Qt plugin/PATH environment of the sibling `cli/studio/song` checks.
Properties: `PASS_REGULAR_EXPRESSION "realise_offline_check: OK"`, `RUN_SERIAL TRUE`, `TIMEOUT 300`.

## Output lines (one per mode)

```
<mode> exit=<n> playable=<yes|no> notes=<n> attempts=<d> lookups=<d> objects=<d> connections=<d> verdict=<pass|fail[: counters]>
```

Then `realise_offline_check: OK`, or `realise_offline_check: FAIL <n>` with one `FAIL <reason>` line per broken
expectation.

## Expectations
| mode | input | provider state | expected verdict |
|------|-------|----------------|------------------|
| ac01_mgl | main-01.mgl | key, consent, stand-in | pass; second run byte-identical |
| ac01_project | project imported from main-01.mgl | key, consent, stand-in | pass |
| ac01_offline | main-01.mgl | none | pass |
| plant_send | main-01.mgl + one send to the stand-in | key, consent, stand-in | fail: attempts, connections |
| plant_refused | main-01.mgl + one policy-refused send | key, consent, stand-in | fail: attempts |

## Product interface
Unchanged: `studio snapshot` arguments, envelope and output bytes. No new CLI command, MCP tool, schema literal or studio
action, so the interface index is not regenerated.

## Never
No connection outside 127.0.0.1; the fake key never appears in any output line or file in the work dir.
