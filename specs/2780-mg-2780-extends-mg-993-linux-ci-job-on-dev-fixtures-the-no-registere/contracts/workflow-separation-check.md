# Contract: ci_workflow_separation_test.cmake

`cmake -DROOT=<repo> -DWORK=<dir> -DPART=ac01|ac03 -P tests/governance/portability/ci_workflow_separation_test.cmake`

- ac01 OK: `backlog.r8_507.ac01: OK (macos-ci build jobs on macOS runners: <ids>; control jobs: <ids>, 4 planted refused)`
- ac03 OK: `backlog.r8_507.ac03: OK (<n> workflows named by file: <names>; no macOS runner or preset outside macos-ci, 3 planted refused)`
- Refusal: `FAIL acNN: <file>[ job <id>]: <reason>` and a fatal error.
- An accepted planted tree: `FAIL acNN: planted '<label>' was accepted` and a fatal error.
Reads only `<ROOT>/.github/workflows`; writes only under WORK.
