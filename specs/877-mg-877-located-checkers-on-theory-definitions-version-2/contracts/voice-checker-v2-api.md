# Contract: located checkers, definitions version 2 (MG-877)

## Voice-leading checker (checkers.h)
- `checkVoiceLeading(p, {definitionsVersion = 2, input, preprocessing, rules})`.
- `voicedPassageFromNotes(nl, texture, definitionsVersion)`: version 2 accepts overlapping notes in one voice (sorted
  by onset required).
- `voiceRuleIdsV2()`: the eight version 1 rules plus `vl.dim_to_perfect_fifth` (definitions order, new rule last).
- Errors: `theory.notes_invalid` (bad options, unknown rule), `theory.voice_not_monophonic` (version 1 only),
  `theory.preprocessing_missing` (version 2, performed, no `pre/1`; message names the passage id).
- Report JSON (`mg.theory.voice_report/1`): version 1 unchanged. Version 2 adds `definitions_version: 2`,
  `definitions_sha256` = 202eeebd...; `preprocessing: "pre/1"` when applied; `diagnostics` (array of findings and
  `{tick, voices, reason: "off_grid"}` entries) when non-empty. Findings: `definitions_sha256` version 2.

## Preprocessing helpers (preprocess_v2.h)
- `separateSep1(voice) -> vector<PassageVoice>`: unchanged single voice when no overlap; else lines `<name>.<k>`.
- `applyPre1(notes, ppq) -> {notes, offGridOnsets}`.

## Cadence entry point (checkers_cadence_v2.h)
- `checkCadencesDefinitionsV2(c, CadenceV2Options)` -> Result<CadenceV2Result>; errors
  `theory.preprocessing_missing`, plus the MG-753 errors. Always uses the MG-885 V2 quantisation guard.
- `toJson(CadenceV2Result)`: MG-753 JSON of both modes plus `definitions_version: 2` and, when applied,
  `preprocessing: "pre/1"`.
