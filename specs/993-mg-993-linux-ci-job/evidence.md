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
