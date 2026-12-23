# Quickstart: MG-4193

    midigenesis export tests/fixtures/midi_export/value-limits-bad.mgproj --out bad.mid
      -> exit 0; stderr has four midi_value_limited lines (contracts/report-lines.md) and export_drop: value_limited=4
    midigenesis export tests/fixtures/midi_export/value-limits-good.mgproj --out good.mid
      -> sha256=3500eff0a32be7d75180a66b724029e8bb81a60cee1aa3dbfcdf1267abe468c4, no midi_value_limited line
    midigenesis pipeline PIPELINE.json --project bad.mgproj --out x.mid
      -> the same four midi_value_limited lines (FR-007); tests/cli/midi_value_limits.cmake writes the pipeline it uses
    midigenesis preview contour_arch --seed 3 --key D:dorian --out y.mid
      -> one midi_key_approximated line (FR-007)

Planted (C:/GIT/MidiGenesis-tmp/spec-handover): planted-4193-pipeline-preview-silent.patch turns cli.midi_value_limits and
cli.midi_writers_report red; planted-4193-more-writers-silent.patch turns these two and test_generator_browser red.

Tests: `ctest -R "^(core\.midi_value_limits|cli\.midi_value_limits|cli\.midi_writers_report|test_generator_browser)$"`.
