# Implementation Plan: MG-3497

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-12

Core (Qt-free): `include/midigenesis/generators/rhythm_guide.h`, `src/generators/textures/rhythm_guide.cpp`
(hatsPerUnit, countAdditiveHits, rewriteAdditiveHats, compareAdditiveGroupings). CLI `additive-compare` in
`src/cli/main.cpp`, README row. Order sites: two `std::sort` rows in `tests/core_standalone/order_sites.tsv`.
Tests: `tests/core_standalone/additive_groupings_check.cpp` (parts roles, counts, hats), `tests/cli/additive_compare.cmake`.
