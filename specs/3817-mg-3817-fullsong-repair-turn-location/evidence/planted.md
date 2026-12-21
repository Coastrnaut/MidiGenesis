# Planted faults

Method: one temporary build of `mg_qt_tests` holds the faults behind the environment variable `MG_PLANT`; each run switches one
on. The faults were never committed. Control run (`MG_PLANT=none`): all three tests of the group pass.

| Fault | Test | Result | Failing line |
|---|---|---|---|
| the turn carries codes only while the option is on | `fullsong.repair_turn_location` | failed; the other two passed | `'lines.size() == c.lines' returned FALSE` for `fsd_invalid_then_valid plan_only`; the turn shown holds `"issues":["ingest.track","ingest.scope","ingest.range"]` and no lines |
