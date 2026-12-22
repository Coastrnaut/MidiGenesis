# Contract: plan marks and provenance reader

## CLI
- `midigenesis export ... --plan-marks`: full_composition.mid carries plan marks. Refused with `--out` like other bundle flags.
- `midigenesis midi-export ... --plan-marks`: song.mid carries plan marks.
- Without the flag every file keeps its bytes.

## Import warning
- `import.plan_mark_ignored` at track <N> tick <T>: one per plan mark left out (bad JSON, value out of range, unknown
  motif, no matching note, duplicate motif id).

## Reader
- readAiProvenance(SmfFile) and readAiProvenanceXml(xml) give ReadProvenance; `marked` false and every field empty when
  there is no MG-1225 mark (a licence alone is still given).
