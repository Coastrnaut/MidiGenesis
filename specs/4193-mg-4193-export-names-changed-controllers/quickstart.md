# Quickstart: MG-4193

    midigenesis export tests/fixtures/midi_export/value-limits-bad.mgproj --out bad.mid
      -> exit 0; stderr has four midi_value_limited lines (contracts/report-lines.md) and export_drop: value_limited=4
    midigenesis export tests/fixtures/midi_export/value-limits-good.mgproj --out good.mid
      -> sha256=3500eff0a32be7d75180a66b724029e8bb81a60cee1aa3dbfcdf1267abe468c4, no midi_value_limited line

Tests: `ctest -R "^(core\.midi_value_limits|cli\.midi_value_limits)$"`.
