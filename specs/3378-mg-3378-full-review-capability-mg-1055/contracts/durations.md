# Contract: durations (adds to specs/3056.../contracts/playing-report.md and specs/1055-mg-1055-inspector-findings/contracts/inspector-findings.md)
Playing report JSON: top-level `arrangement_beats`, `arrangement_seconds`; per track `note_beats`, `note_seconds`,
`pedal_sustained_beats`, `pedal_sustained_seconds`. No field sums them. Text clause per track:
"notes sound N beats, the pedal holds M more; the arrangement is K beats".
note.hanging: `extra.durations` as in data-model.md. Gated contracts are not edited; this file is the addition.
