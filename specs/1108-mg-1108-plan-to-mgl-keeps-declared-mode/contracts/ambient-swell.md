# Contract: ambient_texture swell and the FB-028 acceptance

## Engine rule (`ambient_texture`)
| Context at the swell bar | Third above the root |
|---|---|
| chord with a major third | major (16 semitones above the swell root, as before) |
| chord with only a minor third | minor (15) |
| no chord or chord without a third; key scale has the major third above the root | major (16) |
| same; scale has only the minor third | minor (15) |
| neither | none |

Unchanged: drone, sparkles, density cap, register clipping, RNG order, note order.

## CLI acceptance (`cli.r6_lab_arm_minor_mode`)
Input: P001 from docs/lab/engineering/protocol/prompts/tuning.json (text, genre hint, tempo hint), seed 2026.
For each of `--arm A1` and `--arm A2` with `--key-report --json`, run twice:
- exit 0 and the two outputs byte-identical;
- `result.key_report.declared` = `D minor` and `result.key_report.stored` = `D minor`;
- `result.key_report.notes_only.key` tonic 2 (D) and mode `minor` (`mode_agrees` true);
- `result.key_report.pc_histogram[6]` (F#) < 0.01.
Pass line `cli.r6_lab_arm_minor_mode: OK`; any failure prints `FAIL:` lines and ends with a fatal error.
