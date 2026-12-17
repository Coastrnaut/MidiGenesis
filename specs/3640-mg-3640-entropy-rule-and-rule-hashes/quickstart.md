# Quickstart: MG-3640

Prerequisite: a bin folder with `midigenesis.exe` and `mg_evidence.exe` (review-serve), copied out of any slot or gate
tree (e.g. C:/GIT/MidiGenesis-tmp/funk-bin-d154).

1. `python -I -B scripts/experiments/review/tests/entropy_rule_test.py --bin-dir <BIN>` -> `entropy_rule_test: OK`
   (E1 math, fail/pass fixtures, grandfathering order, stamp, rule hashes).
2. `MG_BIN_DIR=<BIN> python -I -B scripts/experiments/review/tests/accept_test.py <BIN>` -> `accept_test: OK` (end to end on the funk
   fixture: stamp `128-142+RG7+HD1+E1` for an unregistered step, `+E1` dropped by `--e1-report-only`, rule hashes equal
   independent file hashes).
3. Report-only measurement of the 8 strict steps: run accept.py on `C:/GIT/MidiGenesis-tmp/f19/acceptb11/c<t>.json` as in
   `f19/d154/run.sh`; read `e1` from each verdict; status unchanged (grandfathered by the built-in list).
