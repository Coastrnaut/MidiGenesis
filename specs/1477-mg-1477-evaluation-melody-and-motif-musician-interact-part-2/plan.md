# Implementation Plan: MG-1477

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-13

`src/generators/catalog.cpp`: opt-in ParamSpec `harmonicity` on `chord_tone_weighted`; the weight reads it (default 4).
Golden `tests/resources/generated/reference/catalog/strategies.md` row 97 lists the parameter. Test
`tests/core_standalone/harmonicity_dial_check.cpp` (`core.melody.harmonicity_dial`) measures with the analysis metric.
