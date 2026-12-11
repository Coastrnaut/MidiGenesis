# Readers (MG-1188)

Taken with plain `git grep -l -F` for `governance/r6`, `governance/r7`, `governance/r8`, `ledger_cpp/r8`,
`journeys/r6` and the relative forms `${CMAKE_CURRENT_LIST_DIR}/r6|r7|r8/` and `${_mg_ledger_dir}/r8/`
(all-namers.txt: 358 files).

- Live readers repointed (67 files plus tests/governance/CMakeLists.txt and tests/ledger_cpp/CMakeLists.txt relative
  includes): CMake includes and drivers, tools/repo_check/checks (authority_matrix, freeze_pass, python_census,
  spec_readers, stats_oracle_coverage, windows_only_labels), tests/repo_check/batches/r8-g*.cmake,
  tests/cli/CMakeLists.txt, tests/cmake/*, tests/harness/harness.cmake, tests/r6 sources naming the moved files,
  cmake/test_selection_map.tsv, scripts/experiments/README.md and evidence.py (comments naming
  thin_wrappers_retained.txt), tests/evidence/sources/dispositions.tsv, tests/governance/dispositions.json (invariant
  text), docs/lab/engineering/process/regression-and-ci.md and engineering-allow-list.tsv.
- Records left unchanged: specs/, .autonomy/, docs/lab outside the engineering living file above (rounds/ records,
  backlog/plan.md and claude-md-proposal.md, steer.md, macos.md, research notes), tests/fixtures/ (MG-1187).
- The pinned file tests/governance/r8/mg965_reconciliation.tsv names one moved path in its recorded consumer column;
  it is left byte-identical (hash-registered record).
- Moved files: comment-only rewording of round markers (Studio 2.0 / AI-first / platform and tooling / reengineering
  backlog; plan ids such as `(R6-059)` dropped, MG ids kept); tests/journeys/README.md points at r6/goldens.
