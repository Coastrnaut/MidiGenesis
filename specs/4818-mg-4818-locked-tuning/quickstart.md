# Quickstart: MG-4818

1. `ctest -R "mg4818|test_mgl_editor"` runs the rule, the routes and the plants.
2. By hand: compile a plan with `TUNING EDO19 ...` to a project, lock a track in it, then
   `midigenesis mgl compile other.mgl --base song.mgproj --out x.mid` with another `TUNING` (refused, both named), with another
   `KEY` (refused, key and tuning named), without `TUNING` (accepted, note `mgl.compile.tuning_kept`).

Planted faults: the lock check without the key `tuning`; the compile without the kept tuning. Each must turn the check red.
