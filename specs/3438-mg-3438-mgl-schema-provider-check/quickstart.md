# Quickstart: MG-3438

`ctest --preset agent-ninja-release -R "^core\.mgl_schema_provider$"`

## Results


2026-12-21, slot 7, build/windows-msvc-ninja Release: all pass in one targeted run (32 tests, 0 failed apart from governance.interface_index before the index regeneration, see the last id). core.mgl_schema_provider: the shipped schema is refused, 130 problems: minimum 37, maximum 37, minLength 25,
maxLength 25, oneOf 3, additionalProperties 2, optional-parameter limit 1 (90 optional parameters, limit 24); planted
minimum and oneOf refused. AC-2 not met: see research.md (needs an owner or research decision).
