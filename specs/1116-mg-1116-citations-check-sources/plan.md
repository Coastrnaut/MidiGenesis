# Implementation Plan: MG-1116 Citations check sources (F43-D2)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after the experiments end and MG-1017 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Baseline: on the base commit, save the current recount output (per reason, total, provenance-gated count,
   summary agreement) to `tests/fixtures/citations/baseline-recount.json` with the base SHA ([data-model.md](data-model.md)).
2. Rule: port `integrate.py`'s `countable` and `review_order` (and the revision >= 3 provenance gate) to C++ in
   `tools/evidence/sources.cpp` (the MG-1017 home), exposed as `mg_evidence sources recount --paper <dir> [--pin <commit>]`.
3. Inputs: the recount reads `sources.md` and `assertionoutline.md` when research's merge has landed (MG-1121),
   otherwise the old paths from git objects at a pinned commit (`git show <commit>:<path>`, sha256 checked).
4. Tests: `tests/r6/paper/citations/citations.cmake`: `governance.r6_citations_recount` calls the C++ recount and
   compares it with the baseline; new `governance.r8_citations_rule_parity` (C++ rule vs baseline and the planted
   fixtures; hashes the 10 paths `integrate.py` writes before and after) and `governance.r8_citations_readers` (reader
   search).
5. Rename: `git mv docs/lab/paper/SOURCES.md docs/lab/paper/sources.tmp.md` then `git mv ... sources.md`, with the
   readers (`scripts/experiments/citations.py`, the recount, any check naming it) in the same change.
6. Python: `scripts/experiments/citations.py` `recount` stops importing `integrate.py` (thin call to the C++ recount);
   its other subcommands unchanged.

## Technical Context

**Language/Version**: C++20 (mg_evidence), CMake 3.25; Python only in the existing experiments script |
**Primary Dependencies**: MG-1017 `mg_evidence sources` | **Testing**: `governance.r6_citations_recount`,
`_keys`, `_cache_hashes`, `_source_pins`, new `governance.r8_citations_rule_parity`, `governance.r8_citations_readers`
| **Target Platform**: Windows x64 record; Linux, macOS CI | **Constraints**: offline; no write to paper files other
than the rename; `integrate.py` never executed | **Scale/Scope**: about 3 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++ rule; Python reduced, per Round 7/8 amendments) | PASS |
| II Offline (no network; git objects only) | PASS |
| V Evidence (baseline fixture, parity test) | PASS |
| VI Honest claims (counted links unchanged) | PASS |
| VII Provenance (pinned sources, sha256) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/evidence/sources.cpp, tools/evidence/sources.h (rule + recount)
tests/r6/paper/citations/citations.cmake, tests/fixtures/citations/baseline-recount.json (new), fixtures (unchanged bytes)
scripts/experiments/citations.py (recount thin call)
docs/lab/paper/SOURCES.md -> docs/lab/paper/sources.md (rename only)
```

## Complexity Tracking

None.
