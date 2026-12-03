# Build interfaces (MG-639)

## CMake options and cache entries

- `MIDIGENESIS_COMPILER_CACHE` (BOOL, default ON): allow using an installed sccache.
- `MG_SCCACHE_PROGRAM` (FILEPATH): result of `find_program(... NAMES sccache)`; may be set explicitly. Never downloaded.
- `MG_COMPILER_CACHE_STATUS` (INTERNAL): see data-model.md.
- Configure prints `MidiGenesis: compiler cache <status>[: <detail>]`.

## Test registration helpers (unchanged signatures)

- `mg_test_program(<runner> <name> <sources>...)`: unchanged call; new default AUTOMOC/AUTOUIC/AUTORCC OFF on `<name>`.
- `mg_add_qtest(<runner> <name> <sources>...)`: unchanged (sets AUTOMOC ON).
- `mg_finalize_test_runners()`: unchanged call; additionally fails configuration with
  `Test program <name> (<runner>) needs Qt code generation (meta-object macro or generated include in <file>) but AUTOMOC is OFF: add set_target_properties(<name> PROPERTIES AUTOMOC ON)`.
- `mg_sources_need_autogen(<out-var> <base-dir> <sources>...)`: new helper used by the guard and its test.

## Measuring script

`scripts/build_timing.ps1 -Preset <windows-msvc|windows-msvc-core> -BinaryDir <fresh dir> -Label <label>
-OutDir <dir> [-Steps configure,clean-build,noop-build,touch-test,touch-core,ctest-list,ctest] [-Jobs 16]`.
Refuses the presets' own build trees and a non-fresh directory for `configure`. Exit 1 when any step fails.
