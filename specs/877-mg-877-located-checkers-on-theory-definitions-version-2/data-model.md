# Data model: MG-877

- **VoiceCheckOptions** (+): `definitionsVersion` 1|2 (default 1); `input` score|performed (default score);
  `preprocessing` "" | "pre/1". Validation: version not in {1,2} -> theory.notes_invalid; performed with version 1 ->
  theory.notes_invalid; performed without "pre/1" under version 2 -> theory.preprocessing_missing (names passage id);
  `vl.dim_to_perfect_fifth` in `rules` under version 1 -> unknown rule id.
- **Finding** (+): `definitionsVersion` (JSON hash chosen by it). Evidence (+, version 2 only): `persistence_ticks`
  (crossing), `separation: "sep/1"` (on separated lines), `preprocess: "pre/1"` when applied, `reading_d1:
  "v6_onsets_or_beat"`.
- **VoiceCheckReport** (+): `definitionsVersion`, `preprocessing`, `diagnostics` (findings moved off the verdict list),
  `offGrid` (tick, voices) notes still off the grid after `pre/1`.
- **Separated line**: PassageVoice named `<voice>.<k>`, same track, same range; internal link to source voice index.
- **CadenceV2Options**: base CadenceOptions, `input`, `preprocessing`. **CadenceV2Result**: CadenceResult plus
  `preprocessing`, offGrid count; JSON = MG-753 JSON plus `definitions_version: 2` and `preprocessing`.
