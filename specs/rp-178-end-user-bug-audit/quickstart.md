# Quickstart: validate RP-178

1. Programs: `PATH="/c/Qt/6.11.1/msvc2022_64/bin:$PATH" out/rp178/bin/midigenesis_ws.exe --version` prints a version.
2. Area files: `ls docs/lab/eng-support/bug-audit/area-*.md | wc -l` → 8; each starts with the tree commit and build.
3. Finding fields: for each `### F` block all 8 labels (Impact, Reproduction, Expected, Actual, Location, Fix,
   Acceptance test, Dedup) are present (`python -I` one-liner in tasks.md T020) → 0 missing.
4. Verification: every [blocker]/[major] id appears in verification.md with an outcome.
5. Coverage: area-7 table has a coverage value for every row; every `none` row has a proposed test.
6. Scope: `git diff --name-only <start>..HEAD` touches only docs/lab/eng-support/bug-audit/, specs/rp-178-*,
   docs/lab/paper/ledger.json.
7. Checklists: `grep -c "\- \[ \]" specs/rp-178-end-user-bug-audit/checklists/*.md` → 0.
