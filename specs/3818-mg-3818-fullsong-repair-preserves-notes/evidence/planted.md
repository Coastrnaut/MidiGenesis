# Planted faults

Method: one temporary build of `mg_qt_tests` holds the faults behind the environment variable `MG_PLANT`; each run switches one
on. The faults were never committed. Control run (`MG_PLANT=none`): all three tests of the group pass.

| Fault | Test | Result | Failing line |
|---|---|---|---|
| the changed note is not reported | `fullsong.repair_preserves_notes` | failed; the other two passed | `show(r.changed)`: actual `changed note 1 velocity;`, expected `added note 2 pitch velocity;added note 3 start;changed note 1 velocity;` |
| the record says the song version was not kept | `fullsong.repair_preserves_notes` | failed; the other two passed | `base_revision_kept` returned FALSE |
