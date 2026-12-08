# Quickstart: MG-961

1. Read a skill: .claude/skills/r6-plan-experiment/SKILL.md now names `<evidence>/mg_evidence op plan ...`.
2. Thin-wrapper report (no build needed beyond configure; through the build token):
   `ctest --preset windows-msvc-release -R "^governance\.r7_thin_wrappers$" -V` lists `site` lines and ends with
   `r7_thin_wrappers: OK (report-only, N sites)`.
3. Skills dry paths and O9 (needs midigenesis_ws and mg_evidence built):
   `ctest --preset windows-msvc-release -R "^(governance\.r7_skills_executables|governance\.r6_operator_skills_.*)$"`.
4. The O9 table and path-map rows appear in docs/lab/engineering/rounds/round7/equivalence/orchestration.md row O9.

## Old side of the comparison (T001)

Pre-MG-961 revision: 20f04eb27 (main when MG-961 started; the skill files are unchanged on the branch until T007).
Captured into tests/r6/operator/skills/old_commands.txt (T002).
