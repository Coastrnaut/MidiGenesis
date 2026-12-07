# Track B runbook: Linux, same commit, no patches (MG-993)

Engineering runbook, 2026-12-07 EST, Round 7 group L4. The comparison rules are research-owned and are not restated
here: [reproduction-rules.md](../../../paper/v2/reproduction-rules.md) (units of comparison, Track B tolerances, the
closed list of mismatch causes, reporting). The plan is [reproduction-plan.md](../../../paper/v2/reproduction-plan.md).
Checked by CTest `docs.r7_track_b_runbook`.

## Rules

1. **The run of record is Windows only.** Track B never produces, replaces or overwrites a result of record. Its outputs
   are labelled "same commit, alternate OS and toolchain" and are never called an independent-host reproduction.
2. **Same commit, no patches.** Track B builds the frozen commit (the MG-769 evidence build) unchanged on Linux with the
   `linux-gcc` preset. Any patch invalidates the track: a commit that needs a change to build or run on Linux is reported
   as not reproduced, and the fix lands as a new feature on a later commit, never inside Track B.
3. **Order.** Track B starts only after the Windows run of record exists and its record path is committed. Before that,
   Linux runs use dev fixtures only (the `linux-ci` workflow; `governance.r7_linux_dev_only` refuses a Linux job or
   test that names registered inputs or a registered entry run).
4. **Comparators.** `mg_evidence bundle compare` compares the Track B bundle with the Windows record bundle and
   `mg_evidence equiv compare` compares per-entry outputs field by field (equiv compare), both under the tolerances of
   reproduction-rules.md section 2. These commands come with the evidence groups G1 and G2 (MG-906..MG-912); Track B
   does not start before they are on the frozen commit.
5. **Outputs.** Track B outputs and full diffs go to the private MidiGenesis-out repository, in their own Track B
   folder. This repository keeps only their hashes and the report `docs/lab/paper/v2/reproduction-B.md` (research).
6. **Mismatches.** Each mismatch gets exactly one cause from the closed list of reproduction-rules.md section 3. A
   difference from behaviour the C++ standard leaves unspecified is reported as `library_unspecified` (not reproduced),
   never as a pass. Tolerances, seeds, inputs and code are never changed after a mismatch has been seen.

## Steps (operator, after the Windows run of record)

1. Check out the frozen commit on a Linux x64 host with GCC, CMake 3.25+, Ninja and Qt 6.5+ for Linux (the versions
   used are written to the Track B report). Do not apply any change.
2. `cmake --preset linux-gcc`, `cmake --build --preset linux-gcc-release`, then
   `QT_QPA_PLATFORM=offscreen ctest --preset linux-gcc-release`. A failing build or test ends Track B as not reproduced.
3. Run the registered entries exactly as the Windows record names them (same entry list, seeds and inputs), writing to a
   Track B run folder outside this repository.
4. Compare with `mg_evidence bundle compare` and `mg_evidence equiv compare` against the Windows record bundle.
5. Commit the outputs and diffs to MidiGenesis-out; hand the hashes and the comparator reports to research for
   reproduction-B.md.

## Status

Linux builds are first exercised by the `linux-ci` workflow on main (MG-993); its first green run is confirmed by the
lead. Until then this runbook is a plan, not a record.
