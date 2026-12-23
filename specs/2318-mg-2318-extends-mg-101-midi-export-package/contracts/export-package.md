# Contract: MG-2318

## Bundle

- `BundleOptions::disclosureSidecar` (default false): writes ai_disclosure.json (data-model.md) and lists it in
  manifest.json. `midigenesis export FILE --dir DIR --ai-disclosure`; refused with `--out` (exit 2).
- `BundleResult::dawWarnings`: dawExportWarnings of the written song.

## Production MIDI

- `ProductionResult::dawWarnings`: dawExportWarnings of the written song.

## Warnings (Qt-free)

`exporter::dawExportWarnings(const Composition&) -> std::vector<DawWarning>`; text:
"tempo_map_outlasts_notes: the last tempo or meter change is at bar <b> (tick <t>), after the last note ends at bar <n>
(tick <e>); a DAW may extend the song with silence".

## CLI lines

`daw_warning: <text>` on stdout, once per warning, in `midigenesis export` (bundle) and `midigenesis midi-export`.

## Tests

`backlog.r8_045.ac01|ac02|ac03` run `mg_core_tests mg2318_export_package_check <case>` and print
"mg2318_export_package_check <case>: OK".
