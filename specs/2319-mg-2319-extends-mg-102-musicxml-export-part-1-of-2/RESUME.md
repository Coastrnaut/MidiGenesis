# RESUME MG-2319
Done: specify..analyze; code for T003-T005, T007-T017 written (not built yet: QUIET at 22:50).
Next: build `mg_core_tests midigenesis midigenesis_ws mg_musicxml_xsd` through the token; run
`ctest -R "^(backlog\.r8_046\.|export\.musicxml_xsd$|cli\.r6_export_report$|core\.musicxml_|core\.r6_export_drop_report|ws\.import\.)"`;
regenerate golden tests/fixtures/r6_export/planted.export_report.json (old sha256 d61f68bb...8b20) with
`mg_core_tests r6_export_report_check <midigenesis> <fixture> <golden> <out> --write-golden`; planted faults per ac.
Pre-change hashes: scratchpad/slot5-g032/pre/all.sha (planted + 4 presets, MIDI and score).
