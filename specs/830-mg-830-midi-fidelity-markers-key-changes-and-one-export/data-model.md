# Data model: MG-830

## ImportWarning (existing, new codes)
| code | when | track | tick |
|---|---|---|---|
| import.marker_misaligned | marker inside a bar; section starts at the next bar line | marker track | marker tick |
| import.marker_unused | empty text, other text on a used bar, start at/after song end | marker track | marker tick |
| import.key_conflict | different keys at one tick, or two keys on one bar | ignored key's track | ignored key's tick |
| import.key_misaligned | key inside a bar; key change at the next bar line | key track | key tick |
| import.key_unsupported | key signature data malformed (size, |sf| > 7, mi) | key track | key tick |
| import.key_text_ignored | mg:key text without an agreeing signature on its track and tick (existing code, now any tick/track) | text track | text tick |

`ImportReport::droppedMeta` also counts each `import.marker_unused`.

## Section (existing) on import
label = marker text; type = label without trailing digits; startBar; bars >= 1; energy 0.5; tension 0.5; locked false.

## Song key / KeyChange (existing) on import
tick 0 -> `Composition::key` (+ `keyDeclared = true`); later -> `KeyChange{bar, key}` ascending by bar, at most one per bar.

## Export report (existing `midi::SmfExportReport`)
rewrites (SmfOverlapRewrite) and keyApprox (SmfKeyApprox) of one written file. Rendered by the helpers in
contracts/export-report.md. Not persisted.

## album::ExportFile (+ field)
`midi::SmfExportReport midiReport` (empty for .mgl and manifest.json).

## exporter::ProductionSmf / ProductionResult (+ field)
`midi::SmfExportReport midiReport` of the song file.
