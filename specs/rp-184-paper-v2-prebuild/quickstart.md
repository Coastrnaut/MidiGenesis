# Quickstart: validating RP-184

1. `python -I out/rp184/build_data.py .` → 42 entries, 42 hashes ok, 80 reasons, grade mismatch `[]`.
2. `python -I out/rp184/check_v2.py .` → 80 worksheet rows; draft and register placeholder sets equal; 17 contrast
   entries with 6 branches each; 0 non-placeholder Round 6 numbers; status.md sha256 equals the committed blob of
   decision-rules.md.
3. `git status --short` → only `docs/lab/paper/v2/` and `specs/rp-184-paper-v2-prebuild/` changed by this feature.
After R6-090: follow `docs/lab/paper/v2/README.md` "Order of use".
