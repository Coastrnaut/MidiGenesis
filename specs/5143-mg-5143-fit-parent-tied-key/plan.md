# Implementation Plan: --fit-parent refuses on a tied or missing key

**Branch**: `feat/small-s1-music-language` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

The fit set-up reads the whole key estimate, which already knows ties and "undefined", in place of its short form.

## Technical Context

**Language**: C++20 | **Storage**: none | **Testing**: CTest, in the gate | **Constraints**: declared keys and clear estimates give the same bytes

## Constitution Check

Command line only, no network: passes. No risk area (decision 494).

## Files

```text
src/cli/main.cpp            fitSetup: two refusals
tests/cli/preview_fit.cmake part 9
docs/cli/README.md          one sentence at --fit-parent
```

## Design

`analysis::estimateKeyWith` with default options is what `estimateKey` wraps, so a clear estimate gives the same key. Undefined or tied →
`[cli.fit]` refusal like the others there, before any note is made. No data model, no contract.
