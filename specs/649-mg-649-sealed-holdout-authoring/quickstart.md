# Quickstart: Sealed holdout authoring

Prerequisites: Python 3 on PATH, a configured `windows-msvc` tree (configure only; no build needed).

1. Self-tests (negative cases on temporary copies):
   `python -I tests/r6/holdout_sealed/check_holdout_sealed.py --self-test` → ends with `self-test: OK`.
2. Repository check:
   `python -I tests/r6/holdout_sealed/check_holdout_sealed.py` → ends with `holdout sealed: OK`; prints `holdout files: verified 72/72` in the main checkout or `holdout files: directory absent, comparison skipped` elsewhere.
3. CTest: `ctest --preset windows-msvc-release -R "^(governance\.r6_holdout_sealed)"` → 1 test passes.
4. Governance and docs suite: `ctest --preset windows-msvc-release -R "^(governance|docs)\."`.

Contracts: [sealed-sha256-format.md](contracts/sealed-sha256-format.md), [authoring-record.md](contracts/authoring-record.md).
