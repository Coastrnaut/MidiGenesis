# Implementation Plan: TD 9 step 4 inner-voice exception on two version 2 labels (MG-882 amendment A2)

**Branch**: `feat/mg-887-893-amend1206b` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Amendment A2 (new file theory-definitions-v2-amendment-2.md) records research's reading of TD 9 step 4 under V8 item
3. The fixture generator (scripts/experiments/validity.py `theory write-v2`) skips A1's finding for the two passages and
marks them A2 (`changes` ["C2", "A2"], rule back in `expected_absent`), and the manifest records A2. The reference
checker (scripts/experiments/theory_reference/theory_reference.py, `check_tendency_tones_v2`) applies step 4 with TD 9
step 3's r before the V8 item 1 test; its test file gains step-4 cases. The protocol gets a section 9 entry, the
reference version 3 row, change-log row R3-1 and new frozen hashes. Written from the definitions text only; no C++
checker is read (clean-room rule of the protocol).

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I` (experiment and evidence pipeline)
**Primary Dependencies**: none
**Storage**: JSON fixtures under tests/r6/theory/fixtures-v2/
**Testing**: governance.r6_theory_reference, _frozen, _selftest, governance.r6_theory_definitions_v2,
core.r6_theory_fixtures_v2_load
**Target Platform**: Windows x64
**Project Type**: research tooling and fixtures
**Constraints**: version 1 outputs and fixtures byte-identical; 19 other A1 labels byte-identical; dev split only
**Scale/Scope**: 2 labels, 1 checker branch, 1 amendment file

## Constitution Check

- No product (C++) change; Qt-free core untouched. PASS
- Python only in scripts/experiments (owner rule), added to existing files. PASS
- Preserve historical fixture hashes or version changes explicitly: the manifest is regenerated and the protocol's
  frozen hashes and version row record the change. PASS
- No fabricated evidence: research recheck quoted with its commit. PASS

## Project Structure

```text
docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-2.md   # new: A2
docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md          # section 9 entry, 12.1 row, R3-1, hashes
scripts/experiments/validity.py                                                    # A2 in relabelled() and the manifest/check
scripts/experiments/theory_reference/theory_reference.py                           # step 4 with TD 9 step 3 r (version 2)
scripts/experiments/theory_reference/test_theory_reference.py                      # step 4 cases
tests/r6/theory/fixtures-v2/{manifest.json, dev/<two labels>}                      # regenerated
```

## Complexity Tracking

None.
