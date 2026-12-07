# Quickstart: MG-993

Windows (slot root, through the build token):
1. `cmake --preset windows-msvc-ninja`; build `agent-ninja-release`.
2. `ctest --preset agent-ninja-release -R "^(governance\.r7_linux_dev_only|docs\.r7_track_b_runbook)$"` -> both pass
   with their planted cases refused.
3. `git diff main -- .github/workflows/windows-ci.yml` -> empty.
4. `ctest --preset agent-ninja-release -R "^(governance|docs)\." -j 8` -> no new failure.

GitHub (lead, after merge and push): the `linux-ci` run on main; expected green; failures are reported per test and
fixed in scoped follow-ups.
