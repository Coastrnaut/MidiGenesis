# Planted faults

Method: one temporary build of `mg_qt_tests` holds the faults behind the environment variable `MG_PLANT`; each run switches one
on. The faults were never committed. Control run (`MG_PLANT=none`): all three tests of the group pass.

| Fault | Test | Result | Failing line |
|---|---|---|---|
| generator notes and tool selections are both recorded as model output | `fullsong.record_tool_selections` | failed; the other two passed | `o.generator == {0, 1}` returned FALSE |
