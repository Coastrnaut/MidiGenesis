# Implementation Plan: Key-estimate `as` profile with verified values

**Branch**: `feat/mg-745-876-theory-followons` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Blocker (feature stops here)

The 24 profile values of Albrecht and Shanahan 2013 (Music Perception 31(1), doi:10.1525/mp.2013.31.1.59; source
register S1260) could not be read from the primary source on 2026-12-06:

- the DOI resolves to the publisher's page, which refuses an automated fetch (HTTP 403);
- the scholarly index lists the article as closed access with no open full-text location;
- no institutional copy is available to this offline agent, and spending or credentials are out of scope.

Secondary copies (later papers, code libraries, web pages, memory) never count (spec Clarifications Q1). So, per the
spec (Clarifications Q2) and the lead brief, MG-876 stops at plan: no tasks, no code, no fixture values. `as` stays
refused everywhere with `key.unknown_option` (MG-736 behaviour, unchanged, already covered by `core.r6_key_modes`).

**To unblock** (owner or a person with access): read the article's major and minor profile table and record source,
doi, page, table number, the 24 values and the checker's name in `tests/r6/theory/key/as-profile-verification.json`;
set S1260 `verification_level` to "full text"; then run tasks and implement from this plan unchanged.

**Deferred past Round 6** (owner decision via the PM, 2026-12-06: "Defer past Round 6"; amendment followups1206b):
the ledger record stays blocked with that reason, E52 runs without the `as` arm, and `as` stays refused with
`key.unknown_option`. The "To unblock" steps above stay valid for a later round.

## Summary

Add `profile: as` to the single key-estimate module (`src/analysis/key_estimate.cpp`, MG-736): the verified AS 2013
major and minor vectors, Euclidean matching on sum-normalised vectors (variant 1 of MG-736 spec "Deferred to MG-876"),
the whole-passage caveat in the result metadata, and the verification fixture checked by a new test.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets). **Primary Dependencies**: mg_core analysis only; no Qt, no network.
**Storage**: none; the verification fixture is a committed JSON file. **Testing**: `core.r6_key_as_profile_verified`
(new), `core.r6_key_modes`, `core.r6_key_shipped_equivalence`, `core.r6_key_notes_only_ignores_chords` (unchanged).
**Target Platform**: Windows x64. **Constraints**: Pearson modes byte-identical; offline. **Scale**: 24 values.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchain | C++/CMake only | pass |
| II Offline deterministic core | pure table + distance in mg_core | pass |
| VI Honest quality | values only from the primary source; refused until verified | pass |
| VII Provenance | S1260 in the register; nothing copied into the repo before verification | pass |

## Design (for the unblocked run)

- `KeyOptions.profile` accepts `as` only when the compiled table carries `kAsProfileVerified = true` (set in the same
  commit as the fixture); otherwise `key.unknown_option` (today's message).
- Matching: `as` -> Euclidean distance between the sum-normalised input vector and each sum-normalised rotated profile;
  the smallest distance wins; ties follow the D7 rule; `kk`/`temperley` stay Pearson.
- Metadata: `match: "euclidean"`, `caveat: "whole-passage procedure with the AS 2013 profile and Euclidean matching;
  not the AS 2013 first/last-eight-measures model"`.
- Fixture `tests/r6/theory/key/as-profile-verification.json` {source, doi, page, table, major[12], minor[12], checker,
  date}; the test compares it with the module table and checks the 12a, 12b and 12d distances (re-derived if the
  verified values differ from variant 1).
- Studio `theory key --profile as` (MG-757) refuses `as` with the module's error until then.

## Files (unblocked run)

| File | Change |
|---|---|
| src/analysis/key_estimate.cpp, include/midigenesis/analysis/key_estimate.h | `as` table, Euclidean match, metadata |
| tests/r6/theory/key/as-profile-verification.json, tests/r6/theory/key/as_profile_check.cpp | fixture, test |
| docs/lab/engineering/research/register/sources/S1260.json | verification level after reading |

## Done in this step

- S1260 registered (bibliographic record, pending verification) with feature map MG-876; inventory row in
  docs/lab/engineering/rounds/round3/research/research-review.md.

## Known issues

- Blocked: see "Blocker". No product change in this branch for MG-876.

## Complexity Tracking

No constitution violation.
