# Planted faults

Method: one temporary build of `mg_core_tests` and `midigenesis_ws` held the faults behind the environment variable `MG_PLANT`; each run switched
one on. The faults were never committed. Control run (`MG_PLANT=none`): all five album tests pass.

| Fault | Test | Result | Failing line |
|---|---|---|---|
| a missed field is reported as pass | `backlog.mg_3826.ac01_album_slot_fields` | failed; the other four passed | `brightness missed: brightness is pass (wanted 'bright', found 'dark (mean pitch 44.0)')`; the same for `metre`, `form_template`, `bars` and `transform` |
