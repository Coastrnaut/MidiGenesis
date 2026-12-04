# Quickstart: RP-174

From the research worktree root:

1. `python -I docs/lab/eng-support/tools/rp174_validate.py --self-test` → every fixture PASS, exit 0.
2. `MSYS_NO_PATHCONV=1 git show origin/main:docs/lab/engineering/research/sources.json > out/eng-support/rp174/head-sources.json` (same for source-register.md), then `python -I docs/lab/eng-support/tools/rp174_layout.py roundtrip out/eng-support/rp174/head-sources.json` → `dir roundtrip equal (sources order kept): 1124 files ...` and `jsonl roundtrip identical`; `to-dir` then `--register out/eng-support/rp174/register` → 0 errors, 10 warnings.
3. `python -I docs/lab/eng-support/tools/rp174_validate.py --register out/eng-support/rp174/head-sources.json --markdown out/eng-support/rp174/head-source-register.md` → the pre-existing findings listed in the spec document (exit 1 while the markdown damage remains).
4. `python -I docs/lab/eng-support/tools/rp174_replay.py` → summary JSON equal to the numbers in the spec document; `out/eng-support/rp174/replay.json` written; `git count-objects` of the repository unchanged.
5. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` → unaffected (no product files changed).
