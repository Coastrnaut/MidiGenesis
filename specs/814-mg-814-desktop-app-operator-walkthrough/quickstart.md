# Quickstart: Desktop-app operator walkthrough

1. Read docs/lab/engineering/rounds/round6/operator/desktop-app.md.
2. Run the checks: `ctest --preset windows-msvc-release -R "^(docs\.r6_operator_desktop_walkthrough|docs\.r6_operator_walkthrough_no_settings)$"`.
   Expected: both pass; the desktop check reports the step count and the number of commands, the no-settings check 0
   findings, and each its planted defects reported.
