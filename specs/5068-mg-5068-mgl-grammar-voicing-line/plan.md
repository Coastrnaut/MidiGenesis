# Implementation Plan: The VOICING line of the MGL grammar is right

**Branch**: `feat/small-s1-music-language` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

One sentence changes in both places of the page; one test case compares page and program.

## Technical Context

**Language**: C++20 test, Markdown page | **Storage**: none | **Testing**: CTest, in the gate | **Constraints**: no product code changes

## Constitution Check

No product change, no Qt, no network, no new file type: passes. No risk area (decision 494).

## Files

```text
docs/mgl/grammar.md                                 both VOICING texts
tests/core_standalone/mgl_heard_words_check.cpp     new case voicing_page
tests/mgl/CMakeLists.txt                            registers mgl.grammar.voicing_page (in the gate)
```

## Design

The case reads the page, takes the words between `"VOICING" (` and `)` in both places, and requires the program to accept each and to
refuse a sixth; every voicing that the program's own error text offers must be on the page. A table pairs each phrase of the page with
the notes of C4 E4 G4 B4 and of C4 E4 G4. Nothing is stored: no data model, no contract.
