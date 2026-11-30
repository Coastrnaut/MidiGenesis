# Research: MG-001 Repository bootstrap

## Generator
- **Decision**: `Visual Studio 18 2026` multi-config generator with `architecture: x64`.
- **Rationale**: works from a plain shell (no Developer Prompt), multi-config gives Debug/Release from one configure.
- **Alternatives**: Ninja Multi-Config (needs vcvars environment; deferred as optional preset), NMake (single config).

## Qt discovery
- **Decision**: `find_package(Qt6)` first (respects `CMAKE_PREFIX_PATH`/`Qt6_DIR`), then `QTDIR`/`MIDIGENESIS_QT_DIR`, then glob `<SystemDrive>/Qt/6.*/msvc20*_64` highest version.
- **Rationale**: no committed personal path; default installer root covers typical hosts.
- **Alternatives**: vcpkg Qt (multi-hour source build; offered via MG-003 manifest as optional).

## Test framework
- **Decision**: QtTest suites via CTest; Qt-free `core_standalone_check` for the core-only configuration.
- **Rationale**: constitution mandates QtTest; the boundary proof must not link Qt.

## Warnings and determinism
- **Decision**: `/W4 /WX /permissive- /utf-8 /Zc:__cplusplus /Brepro`.
- **Rationale**: strict conformance and reproducible objects (MG-004 builds on this).

## Studio smoke
- **Decision**: `--smoke-test` flag quits after 200 ms; CTest sets `QT_QPA_PLATFORM=offscreen` and Qt bin on `PATH`.
