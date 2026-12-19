# Data model: MG-2120

- `AiProvenanceMark.licence` (string, "" = none): when set, `text()` ends in `; licence=<text>` (`;` in the text written as `,`).
- Licence text: 1..256 bytes UTF-8, from `--licence`; refused otherwise (`studio.usage.licence`).
- SMF: copyright meta FF 02 at tick 0, conductor track, before the mark's text event (FF 01).
- MusicXML: `<identification><rights>text</rights>...`.
- Import: `Composition.metadata["licence"]` = first FF 02 text.
- `ExportNotice {code, text}`; `exportNotices()` = [`midi_no_timbre`, `polymeter`] in that order.
