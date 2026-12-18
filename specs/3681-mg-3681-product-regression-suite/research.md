# Research: MG-3681 product regression suite

Backfilled 2026-12-18 under the owner's 12-17 rule ("all features need spec files"). It records the decisions the
built and gated suite follows. No code change.

## R1. Guard every case, add tests only for gaps
- Decision: every acceptance case names an unlabeled ctest, a covering feature or a blocking feature (lead decision,
  17 Dec, reversible). New `regress.*` tests only where no guard existed.
- Rationale: test-product runs every ctest without `full` or `history`; a named unlabeled ctest is the gate guard.
- Alternative: one new test per case (rejected: duplicates existing guards).

## R2. Python-only guards
- Decision (lead ruling, 17 Dec): silent_140 and 141 moved to C++ in MG-3678, and their regress cases followed its
  merge (tasks T008). R8-5, 006, 147 and the 511-513/4096-4097 bundles stay Python-only, listed as recorded gaps with
  their windows_only ctests.
- Alternative: port them here (rejected: out of scope; owned by the accept port line).

## R3. Blocked rows are never faked
- Decision (lead ruling): warm-cache overwrite and the overwritten cold receipt wait on MG-3650; alias migration on
  its owning feature; CRLF lineage on a C++ rule-hash byte-form check. They are listed as blocked with no test.

## R4. The join bug
- Decision (lead ruling): `factory post` read neither `joined` nor `turns`, so a reply joined from several turns was
  posted as a first pass. Fixed here (FR-003) with a planted ctest; recorded as MG-3657 amendment 001.

## R5. Term-set deviation
- Decision: `regress.term_set` guards term-set invariance (transposed and emptied BASS keep `terms_equal_O` pass with
  nothing missing) and the silent-lead refusal (`chart.analysis.lead`). A failing `terms_equal_O` cannot be planted
  from a chart edit, because the term set is fixed per dialect and weights; accept.py's own term-set check stays
  Python.

## R6. Route fallback (follow-up, 17 Dec)
- Decision: `runFactory` refuses a real route other than the arm's with `factory.route_mismatch` before any sender
  exists; `regress.route_fallback` guards it (tasks T009).

## R7. Fixtures
- Decision: the dev fixture tests/fixtures/chart/funk-002.mgchart and planted synthetic files only (FR-004); no
  private or historical replay.
