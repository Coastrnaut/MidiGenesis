# MG-1162 planted reproduction legs (CTest evidence.reproduce_labels)

What this is: planted reproduction legs for the reproduction label test of `mg_evidence`.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the test is named in the title.

Each row is one planted leg under legs/. The driver (tests/evidence/reproduce_labels.cmake) copies the leg into its own
scratch folder, fills `@SHA@` with HEAD, `@TREE@` with HEAD's tree, `@OTHERTREE@` with a tree that differs, and
`@LOGSHA@`/`@HOSTSHA@` with the sha256 of the build.log (naming HEAD) and host.txt it writes beside the leg. It runs
`mg_evidence reproduce label --leg ... [--track tracks/<track>.json] --protocol protocol.tsv --out ... [--claim-origin
<claim>]`, checks the exit code and the stdout labels, and byte-compares a written record with expected/<case>.json
(same placeholders). Every case runs twice into separate folders; the two records must be byte-equal.

| case | exit | origin | outcome | conflict | track | claim |
|---|---|---|---|---|---|---|
| w-same-host | 0 | same-host | exact | no | all-reproduced | - |
| al1-wsl | 0 | WSL host and toolchain change | exact | no | all-reproduced | - |
| linux-native | 0 | same-team cross-platform (independence not verified) | exact | yes | all-reproduced | - |
| ml1-unverified | 0 | same-team cross-platform (independence not verified) | exact | no | all-reproduced | - |
| ml1-verified | 0 | independent (verified) | exact | no | all-reproduced | independent (verified) |
| not-run | 0 | not_run | unavailable | no | - | - |
| windows-off-host | 7 | - | - | - | all-reproduced | - |
| ml1-claim-verified-without-shas | 7 | - | - | - | all-reproduced | independent (verified) |
| patched-by-list | 0 | patched | unavailable | no | all-reproduced | - |
| patched-by-tree | 0 | patched | unavailable | no | all-reproduced | - |
| patched-with-failed-entry | 0 | patched | unavailable | no | one-failed | - |
| missing-tree-hash | 7 | - | - | - | all-reproduced | - |
| unknown-commit | 7 | - | - | - | all-reproduced | - |
| patched-claim-same-commit | 7 | - | - | - | all-reproduced | same-commit |
| patched-claim-same-host | 7 | - | - | - | all-reproduced | same-host |
| one-within-tolerance | 0 | same-host | tolerance | no | one-tolerance | - |
| one-failed | 0 | same-host | failed | no | one-failed | - |
| one-not-reproduced | 0 | same-host | failed | no | one-not-reproduced | - |
| track-v2 | 0 | same-host | exact | no | all-reproduced-v2 | - |
| track-unknown-schema | 7 | - | - | - | unknown-schema | - |
| zero-entries | 0 | same-host | unavailable | no | zero-entries | - |
| inputs-missing | 0 | same-host | unavailable | no | all-reproduced | - |
| unknown-verdict | 7 | - | - | - | unknown-verdict | - |
| existing-output | 7 | - | - | - | all-reproduced | - |
| usage-no-protocol | 2 | - | - | - | all-reproduced | - |

Exit codes follow the MG-1023 table: 0 written, 7 refused, 2 usage. `existing-output` has its output file created first;
`usage-no-protocol` runs without `--protocol`.
