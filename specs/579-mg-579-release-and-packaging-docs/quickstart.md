# Quickstart: MG-579 Release and packaging docs

1. `python -I scripts/release_docs_check.py` - `release docs: OK`.
2. `python -I scripts/release_docs_check.py --self-test` - every planted defect detected.
3. `ctest --preset windows-msvc-release -R "^governance\.release_docs"` - 2/2.
4. Read `docs/release/packaging.md`: owner-only checks are a separate section; nothing is published.
