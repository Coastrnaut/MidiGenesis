# Research: MG-729 operator wrapper

## R1 One small interface
- Decision: one verb table, one template table, one exit-code table in one readable file.
- Rationale: Yang et al. 2024 (arXiv:2405.15793): a small agent-computer interface with informative feedback; Saltzer and Schroeder 1975 (doi:10.1109/PROC.1975.9939): economy of mechanism.
- Alternatives: a second op.py file (rejected: owner rule "as few files as reasonable"; the plan names studio.py op).

## R2 Validation before process start
- Decision: cache the catalog per session (one recorded `catalog` child) and validate locally.
- Alternatives: run `studio <words> --help --json` per call (starts a process for invalid requests too).

## R3 Runner self-test
- Decision: the planted census entry E93 of the MG-666 runner fixtures, dry run with dev binaries.
- Alternatives: a real E-NN entry (needs frozen-build inputs before MG-769).

## R4 Tests in CMake
- Decision: CMake scripts with string(JSON); Python test harnesses are not allowed under tests/r6/operator/ (MG-869 guard, owner C++/CMake-first rule).

## R5 Replay depth
- Decision: exit code (+ stdout sha256 for studio children, run with --clock/--seed); agent-free replay and per-file hashes are MG-740 and MG-737.
