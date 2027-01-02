# Implementation Plan: The pivot chord's label names its key

**Branch**: `feat/small-s1-music-language` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

The key's name comes from the shared spelling rule; both pivot labels use one helper.

## Technical Context

**Language**: C++20, Qt-free core | **Storage**: none | **Testing**: CTest, in the gate | **Constraints**: no note and no random draw changes

## Constitution Check

Core without Qt and network: passes. No risk area (decision 494).

## Files

```text
src/generators/tonal_motion.cpp                       keyName; pivotLabel for both plans
tests/core_standalone/mg5358_key_by_name_check.cpp    case pivot
tests/core/CMakeLists.txt                             core.mg5358.key_by_name.pivot
```

## Design

`keyName` = `theory::spellPitchClass(tonic, theory::keyPrefersFlats(tonic, scale))` and the scale, as `three_list_diff.cpp` does it. The
test makes both plans in 24 keys, works out the expected names from the table the test already has, and compares the label's chord with the plan's. No data model, no contract.
