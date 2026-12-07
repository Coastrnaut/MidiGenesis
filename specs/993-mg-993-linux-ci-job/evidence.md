# MG-993 evidence

## T001 before state (2026-12-07, branch from main 387fe0603)
- `git diff main -- .github/workflows/windows-ci.yml`: empty.
- Forbidden patterns (research.md R5) in CMakePresets.json and tests/r7/linux*: no match (grep -i).

## T003 workflow review
- .github/workflows/linux-ci.yml: no tab characters; two-space block style as windows-ci; one job
  (`build-test-linux-gcc`) on `ubuntu-latest`, `timeout-minutes: 180`; every step named or a `uses:` action already used
  by windows-ci (checkout@v4, install-qt-action@v4, upload-artifact@v4); no `continue-on-error`, no `secrets.`; the file
  names none of the forbidden patterns.
- No YAML parser is available on the host (no PyYAML, no actionlint; nothing may be installed). The first GitHub run is
  the parser; the lead confirms the first green run on main after merge.

## T010 Windows checks (slot build windows-msvc-ninja Release)
- `ctest -R "^(governance|docs)\." -j 8`: 324/324 passed, including governance.r7_linux_dev_only (0.44 s),
  docs.r7_track_b_runbook (0.15 s) and governance.r7_windows_only_labels.
- `mg_repo_check linux-dev-only --root .`: `OK files=9 linux_workflows=1`; self-test `OK (5 cases)`.
- `mg_repo_check track-b-runbook --root .`: `OK requirements=8`; self-test `OK (5 cases)`.
- Mutation: a line naming the sealed evaluation set appended to linux-ci.yml is refused
  (one DEFECT at linux-ci.yml:92 naming the sealed evaluation set, exit 1); the file was restored with git checkout.

## T011 final (after the group merge of main 871e2faac)

- Full Release ctest (agent-ninja-release, -j 8, --timeout 900, through the build token): 100% passed, 1796 tests, 4079 s.
- `ctest -R "^(governance|docs)\."`: 100% passed, 325 tests.
- windows-ci.yml: zero changed bytes on this branch against its merge base with main.
- Checklists: 0 unchecked items.
- Linux: not run on this host; unverified until the linux-ci job runs on main.
