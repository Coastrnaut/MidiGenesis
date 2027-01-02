# Tasks: A request that never ends is given up after 30 seconds (MG-3117)

**Input**: [spec.md](spec.md), [plan.md](plan.md). Boxes are open for the independent reader; the log is that of the first
gate that holds this commit.

## User Story 1

- [ ] T001 [US1] Both built programs on open connections, one stopped from outside, songs compared (FR-001 to FR-004): `tests/cli/studio/core/test_mg3117_open_pipe.cpp`. Test `cli.mg3117.open_pipe`.
- [ ] T002 [US1] The planted program without the direct end turns the test red: `closeout/plants-small/3117-no-direct-end.patch`, after the owner's go-ahead.

## Dependencies

T002 after T001.
