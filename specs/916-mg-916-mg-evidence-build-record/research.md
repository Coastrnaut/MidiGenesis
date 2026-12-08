# Research: MG-916

## D1 Scope of the freeze port
- Decision: port only the precondition verdict (`build freeze --check-only`) and the three checks; `build freeze`
  without `--check-only`, `--rebuild` and `--rehearse` exit 2 naming evidence.py.
- Rationale: the plan says nothing here runs the freeze; an untested port of the cmake build steps would be a second,
  unexercised freeze path before MG-769. Reversible: MG-964/MG-971 may port the build path later.
- Alternatives: port freeze_build's configure/build steps (rejected: cannot be tested without running a freeze).

## D2 Git access
- Decision: proc.h runGit with the same arguments as evidence.py (`rev-parse --verify --quiet REV^{commit}`,
  `merge-base --is-ancestor`, `show COMMIT:PATH`, `log --format=%H --name-only SC..HEAD`, `rev-parse
  --path-format=absolute --git-common-dir`); revisions cached per check as evidence.py.

## D3 Configurations runner check
- Decision: call MG-915's evidence-build check (runner_checks.h) with the main checkout's out/r6-evidence/<commit>
  folder when it exists; skip otherwise, as evidence.py.

## D4 CLI reference renderer location
- Decision: src/cli/studio_cli_reference.cpp renders from the catalog JSON the generator already builds and the
  envelope keys of the in-process `studio --help --json` envelope; r6_studio_catalog_check gets `cli_reference`.
- Known difference: none expected; the byte comparison against evidence.py cli-reference write runs in the test when
  the studio program and Python are present.

## D5 Exit codes
- Decision: verdicts exit 0; usage 2; missing ledger or git failure 3; invalid JSON 5 (evidence.py classes).
