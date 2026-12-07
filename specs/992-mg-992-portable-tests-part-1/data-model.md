# Data model: MG-992

## Registry entry (tests/windows_only.cmake)
- `name`: CTest test name (string, unique across the registry)
- `reason`: named reason, at least 10 characters, says which Windows-only facility the test needs

## registry.tsv (`<build>/windows_only/registry.tsv`, written at configure)
- one line per registry name: `<name>\t<reason>\t<present>` where present is `1` when the test was registered in this
  configuration and `0` otherwise

## Test listing (`ctest --show-only=json-v1`)
- `tests[].name`, `tests[].properties[]` with `LABELS` (array), `DISABLED` (bool), `MG_SKIP_REASON` (string)

## Rules (validation)
- label `windows_only` present <=> `MG_SKIP_REASON` present; reason trimmed length >= 10
- platform windows: no `windows_only` test has `DISABLED` true; every registry name is in the listing with the label
- platform posix: every `windows_only` test has `DISABLED` true; registry names may be absent
