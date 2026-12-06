# Research: Evidence build freeze

## R1 Match key

- Decision: source commit, build type, /fp mode, Qt flag and compiler version (the five fields MG-666's
  `check_evidence_build` compares); engine version recorded and shown; binary sha256 informational only.
- Rationale: MSVC binaries embed paths and link timestamps, so two builds of one commit differ byte-wise.
- Alternatives: binary sha256 (rejected: a correct rebuild would be refused); /Brepro deterministic linking (rejected:
  a build-flag change to the product, out of scope).

## R2 Where the freeze runs

- Decision: a detached worktree at `{main}/out/r6-evidence/<commit>/src`, fresh build trees per configuration.
- Rationale: slot trees carry local state (preamble P3/P6); `evidence.py cleanroom` (MG-795) already uses a detached
  worktree the same way.
- Alternatives: the gate worktree (rejected: gates are the lead's and are reused); a slot (forbidden).

## R3 /fp:fast probe configuration

- Decision: `cmake --preset windows-msvc -B <fresh tree>` with `CXXFLAGS=/fp:fast` in the environment at the first
  configure; build the Release config of that tree.
- Rationale: CMake appends CXXFLAGS to CMAKE_CXX_FLAGS only at the first configure; the build presets share the
  configure preset's binaryDir, so they cannot be used. MG-645's provenance reads `_M_FP_FAST`, so the tree reports
  `fpMode: fast` by itself.
- Alternatives: a new preset (rejected: build-input change, and product presets are not for ablations).

## R4 Language of the freeze and the checks

- Decision: stdlib Python in scripts/experiments/evidence.py, tests in tests/r6/evidence_build/ registered in
  tests/r6/experiments.cmake.
- Rationale: the R6-230 plan prompt; the experiment-pipeline exception; keeps the feature's commits free of build
  inputs (a C++ check in tools/repo_check would touch a CMakeLists.txt outside tests/).
- Alternatives: `mg_repo_check` subcommands (deferred to a later port if the owner asks).

## R5 Predecessor ancestry

- Decision: each predecessor's ledger `source_revision` (its gated revision, which contains its merge) must be an
  ancestor of the freeze commit (`git merge-base --is-ancestor`).
- Rationale: the gated revision is the commit the evidence names; if it is an ancestor, so is the feature's merge.
- Alternatives: searching merge commits by branch name (rejected: branch names are deleted after merge).

## R6 Later preconditions

- Decision: a committed preconditions record (MG-890, MG-891, MG-894, MG-895) read by the freeze and the
  after-products check, plus an unticked tasks.md freeze task.
- Rationale: the ledger validator orders predecessors by id batch, so later ids cannot be predecessors of MG-769.
- Alternatives: next_action text only (rejected: not machine-checked).
