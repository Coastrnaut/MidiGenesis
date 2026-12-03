# MG-637 evidence: plan directive realization

Branch `feat/mg-637-directives` (slot-1), based on MG-636 (85f6c17f) and merged with local main (fc9e9775, which
already contains MG-636). Spec Kit artifacts: `specs/637-mg-637-plan-directive-realization/`.

## Result per directive

| directive | result | proof |
|---|---|---|
| ENERGY a TO b | realized: per-cell velocity ramp, gain `(0.6+0.4e(t)) / (0.6+0.4a)`, clamped 1..127 | `core.mgl_directives` (ramp oracle, compile with/without) |
| VARIATION v | realized on ENGINE cells (pitched: round(0.5 v n) seeded chord/scale-tone moves of at most 7 semitones inside the register; percussive: velocity +-round(20 v)); `VARIATION 0` and VARIATION without engine material warn | `core.mgl_directives`, `test_mgl_coverage` |
| DEVELOPMENT | seven values realized on odd theme statements (inversion, retrograde, retrograde inversion, augmentation, diminution, fragmentation; SEQUENTIAL moves statement k by k mod 3 scale steps); NONE, unplayed themes and single-statement sections warn | `core.mgl_directives`, `test_mgl_compiler` |
| VOICING | not realized: warns `mgl.compile.no_effect` | 4 surfaces below |
| CADENCE | validated against the chords, notes unchanged: warns `mgl.compile.no_effect` | 4 surfaces below |

No-effect warnings appear in `mgl validate` (`cli.mgl_directive_no_effect`), compile diagnostics
(`core.mgl_directives`), the MG-619 lint (`lint.directive.no_effect`, `core.mgl_lint`, `cli.mgl_directive_no_effect_lint`)
and the studio plan editor (`test_mgl_editor::noEffectWarningIsVisibleAndKeyboardReachable`: row visible, "1 warning"
status, list reachable by Tab, Return moves the caret). CLI capture: `cli-surfaces.log` on `no_effect.mgl`.

## Hash changes (intended)

- `hashes-before.txt` / `hashes-after.txt` / `hashes-diff.txt` (`score_hashes.py`): 119 plans compiled; 111
  byte-identical, 8 changed, each one using ENERGY TO, VARIATION or DEVELOPMENT (reasons in `hashes-diff.txt`). Corpus
  songs, exercises, album fixtures, docs/samples and the other model examples are unchanged; the pre-repair
  pop_bright_window MIDI pin is asserted unchanged in `core.mgl_directives`.
- Model reference pin (`include/midigenesis/mgl/examples.h`): e769d219...8d15 -> 822e59a6...2d6a (text now states the
  realized directives and the no-effect warning).
- Composed planner prompt pins (`songwriter_guide_check.cpp`, MG-628 `contracts/ab-protocol.md`): v1 3f74e628 ->
  a0ea6155, v2 40f9ca1d -> a87c3823, v3 80931bbe -> 41fb7031 (12,710 bytes, inside the 12,800 budget).
- `tests/fixtures/mgl/compile/oracle.json` reference MIDI -> 97974bcb...8b3e.
- Regression library `library_v2.txt`: only `mgl.reference_compile midi_sha256` (07600c7b -> 706f5779).

## Commands

```
cmake --preset windows-msvc
cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"
cmd //c "start /belownormal /wait /b ctest --preset windows-msvc-release -j 8 --output-on-failure"
cmake --preset windows-msvc-core
cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-core-release -j 8"
cmd //c "start /belownormal /wait /b ctest --preset windows-msvc-core-release -j 8"
python -I tests/scripts/mcp_refresh_goldens.py <midigenesis_mcp.exe> 0.1.0
midigenesis mgl examples|coverage --out docs/mgl/...
```

## Logs

`red.log` (red phase), `ctest-release-1.log` (first full run, 6 failures fixed), `ctest-release-2.log` (full Release, 1151/1151
suite after the main merge), `core-release-tests.log` (Qt-free core, 536/536), build/configure logs.

## Limitations

- No listening evidence: whether the ramps, variations and developments sound better is not claimed.
- No real provider runs (Claude/Qwen plans using these directives were not requested or budgeted).
