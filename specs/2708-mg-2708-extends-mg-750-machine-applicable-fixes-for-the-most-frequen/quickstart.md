# Quickstart: MG-2708

1. `midigenesis mgl fix-preview tests/fixtures/mgl/cli/fix_preview.mgl` shows the changed line, the notes and `safe to apply`.
2. Add `--base SONG.mgproj --bars 3..4` to compare with a song for two bars.
3. `midigenesis studio mgl repair --mgl PLAN --provider mock --counterexamples --json` shows the block that is sent.
4. `ctest --preset agent-ninja-release -R "fix_preview|repair_counterexamples|^mgl\.fix_"` runs all tests of this feature.

## Results

Filled in at the end of the implementation.
