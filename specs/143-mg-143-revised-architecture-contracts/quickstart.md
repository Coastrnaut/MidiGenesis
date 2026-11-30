# Quickstart: MG-143
1. `python -I scripts/arch_check.py` → clean.
2. `ctest --preset windows-msvc-core-debug -R governance.architecture` → both tests pass (also Debug/Release).
3. Read `docs/architecture/boundaries.md` and the ADRs under `docs/architecture/adr/`.
