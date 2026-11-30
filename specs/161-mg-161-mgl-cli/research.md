# Research: MG-161 MGL CLI

## R-161-1 Exit codes
- **Decision**: keep the existing CLI convention (0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 generation/export) and
  classify MGL diagnostics by code prefix in core.
- **Rationale**: consistency with MG-121 commands; 2 for usage matches common POSIX tool practice (e.g. BSD `sysexits.h`
  reserves `EX_USAGE` for command-line misuse; many tools use 2). Classification in core keeps it testable without the process.

## R-161-2 Testing exit codes headlessly
- **Decision**: CMake `-P` scripts run the executable with `execute_process`, compare `RESULT_VARIABLE` to the expected code and
  match output with a regular expression.
- **Rationale**: CTest's `WILL_FAIL` only distinguishes zero/non-zero; exact codes need a wrapper. CMake scripts add no new
  tool dependency (Python remains optional for governance tests).

## R-161-3 Atomic outputs
- **Decision**: reuse `writeTextAtomic` / `midi::writeFileAtomic` / `saveProject`.
- **Rationale**: existing, tested helpers (MG-014/MG-121); refused transactions write nothing.

Provenance: standard CLI practice; nothing novel claimed.
