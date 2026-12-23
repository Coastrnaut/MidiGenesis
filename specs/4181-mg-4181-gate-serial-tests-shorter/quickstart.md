# Quickstart: the proof runs

For the agent the lead names, on the lead's go; not during a gate or a quiet window. Needs a fresh configure and a Release build
of this branch (`agent-ninja-release`, build token, `-j 5`), because builds do not re-run CMake.

Three ctest runs go side by side, each with its own test token and `-j 8`, so 24 places are in use as in the gate:

- Run 1, judged: the 15 changed tests and their neighbours (241 tests), five times each, reruns off.
- Runs 2 and 3, load only: other tests of the gate, in pieces, repeated until run 1 ends. Their results do not count.

Tests that stay serial are in no run. Locks and test set-up steps do not work across ctest runs, so tests that share one are
in one run only; the four tests that share the lock of core.experiment_receipts are left out, as they never run beside it.

1. Run `bash C:/GIT/MidiGenesis-tmp/mg4181-proof/run.sh <worktree>`. It stops before any test if one of the 15 is still serial in
   the build, a gate runs or a quiet window is on. It takes about 30 to 60 minutes and holds all three test tokens.
2. Expected: `run 1 exit=0`. A changed test that fails once goes back to serial, with the failure as its reason.
3. Keep `result/`: `times.txt` (run 1 must lie inside both load runs), `run1.log`, `run1.xml`, `lists.txt`, `listing.json`, `commit.txt`.
   The results go into [evidence/proof.md](evidence/proof.md), with the note that the load was made this way.
4. After the next two gates, in amendments/001.md (this folder is not edited after its gate): write the serial part and the changed
   tests' times (SC-004) and any rerun of a changed test (SC-005).
