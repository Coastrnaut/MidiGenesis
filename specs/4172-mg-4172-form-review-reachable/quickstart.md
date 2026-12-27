# Quickstart: MG-4172

After the shared build (new configure needed for the new test files):

1. `ctest -N -R "mg4172"` lists `core.mg4172_form_review` and `cli.mg4172_form_review` (an empty match is not a pass).
2. `ctest -R "^(core|cli)\.mg4172_form_review$" --timeout 900`: both pass.
3. By hand: `midigenesis_ws studio analyze form-review --input song.mgproj` prints one line per section, the scheme and
   the climax; with `--json` the `review` member is the library's review.
4. Regenerate the census, tool catalogue and command catalogue with their `--write` commands and run their checks.
