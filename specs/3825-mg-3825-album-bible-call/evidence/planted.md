# Planted faults

Method: one temporary build of `mg_core_tests` and `midigenesis_ws` held the faults behind the environment variable `MG_PLANT`; each run switched
one on. The faults were never committed. Control run (`MG_PLANT=none`): all five album tests pass.

| Fault | Test | Result | Failing line |
|---|---|---|---|
| a refused, failed or cancelled reply changes the album | `backlog.r8_326.ac02` | failed; the other four passed | `the album stays: refusal`; the same for `timeout`, `uncertain` and the unreadable replies |
| the second opinion changes the bible | `backlog.r8_326.ac02` | failed; the other four passed | `an opinion changes nothing in the album` |
