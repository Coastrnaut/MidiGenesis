# Quickstart: validate MG-584

1. `python -I scripts/ia_catalogue_check.py` - expect `ia catalogue: ... 0 orphans, 0 defects` (exit 0).
2. `python -I tests/scripts/test_ia_catalogue_check.py` - expect `ia catalogue selftest: all N defects detected`.
3. After editing the JSON: `python -I scripts/ia_catalogue_check.py --write-md` re-renders docs/round4/ux/ia-catalogue.md.
4. With an existing Release build tree: `ctest --preset windows-msvc-release -R "^(governance|docs|ux)\."`.
5. Read docs/round4/ux/information-architecture.md: every catalogue home names a page or group described there.
