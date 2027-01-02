# Implementation Plan: A brief in another mode is never called a missed key

**Branch**: `feat/small-s1-music-language` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

The shared key verdict gets a second rule that doesn't judge a mode the estimate can't name; each place that shows the verdict words it.

## Technical Context

**Language**: C++20, Qt-free core | **Storage**: none | **Testing**: CTest, in the gate | **Constraints**: major and minor unchanged; recorded results untouched

## Constitution Check

Core without Qt and network; the changed rule has its own name and the old one stays callable: passes. No risk area (decision 494).

## Files

```text
include/midigenesis/analysis/brief_adherence.h, src/analysis/adherence/adherence_instrument.cpp   KeyVerdictRule V1, V2
include/midigenesis/analysis/analysis.h, src/analysis/analysis.cpp                                AdherenceItem.judged, score
include/midigenesis/analysis/structure_adherence.h, src/analysis/adherence/structure_adherence.cpp  section.key_estimate
src/analysis/adherence/brief_parse.cpp, src/analysis/findings.cpp                                 words
include/midigenesis/shell/adherence_card.h, src/shell/adherence_card.cpp                          "Not judged" lines
tests/core_standalone/requested_key_check.cpp, findings_check.cpp
```

## Design

V2: after an estimate exists, a target whose notes are neither major's nor minor's on its root gives status `not_estimable`, reason
`mode_not_judged`, rule `modes_not_judged_v2`. In the plan check `pass` and `margin` are null, which every reader already handles (a song of
drums alone gives the same). In the brief check the item has `judged: false`, written only then, so other results keep their bytes.
No data model beyond that field, no contract.
