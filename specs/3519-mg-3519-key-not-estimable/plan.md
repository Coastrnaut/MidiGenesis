# Implementation Plan: Key is "cannot be estimated" when no pitched note sounds

**Branch**: `feat/mg-3525-3519-reader-key` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Two reports invent "C major" for a song without pitched notes: the prompt adherence key item (`promptAdherence`,
src/analysis/analysis.cpp) and the studio adherence instrument (`adherenceInstrumentJson`,
src/analysis/adherence/adherence_instrument.cpp). Both read the legacy estimate (`estimateKey`), which keeps C major for
an undefined input by contract. Both now also read the notes-only (and shipped) result of `estimateKeyWith`; when it is
undefined they write the wording of the clarification and null numbers, and the key verdict says it did not run. The
legacy estimate and every output for a defined estimate stay byte-identical. One Qt-free test holds every surface of the
survey on an empty and a drums-only song.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (analysis, theory), mg_mcp not needed
**Storage**: none | **Testing**: CTest, a core standalone check on mg_core_tests plus the existing adherence goldens
**Target Platform**: Windows x64 of record; Linux and macOS compile the same core
**Constraints**: Qt-free core (Principle II), deterministic, no change for songs with a defined estimate, no change to
`estimateKey`/`legacyKey`
**Scale/Scope**: 2 source files, 1 new test, 1 CMake registration

## Constitution Check

| Principle | Plan |
|---|---|
| II. Local-first, deterministic core | change inside mg_core analysis; no Qt, no I/O |
| V. Honest verification | a test on both fixtures for every surface, plus the unchanged goldens for defined songs |
| VI. No unsupported claims | the reports stop claiming a key the notes do not have |

Gate: pass (re-checked after design: pass).

## Design

- `promptAdherence`: compute `estimateKeyWith(c, NotesOnly)` once. Defined: the existing text and verdict, unchanged.
  Undefined: actual = declared key text + " (declared; from the notes the key cannot be estimated (<cause>))" when
  `c.keyDeclared`, else "not run: the key cannot be estimated (<cause>)"; satisfied = the declared comparison when
  declared, else false.
- `adherenceInstrumentJson`: compute `estimateKeyWith` for NotesOnly and Shipped. Undefined notes-only: the key field's
  actual = "cannot be estimated (<cause>)", margin null, pass null (status not_estimable and reason from the existing
  verdict); `realised_key.key` = that wording, `confidence` null. Undefined shipped: `shipped.key` = the wording,
  `confidence` null. A not-given key field (no plan key) shows the wording as actual too.
- Cause text: reason "empty" -> "no pitched note sounds"; "flat_distribution" -> "flat pitch-class distribution".

## Project Structure

```text
src/analysis/analysis.cpp                              # promptAdherence key item
src/analysis/adherence/adherence_instrument.cpp        # key field, realised_key, shipped
tests/core_standalone/key_not_estimable_check.cpp      # NEW: core.key_not_estimable
tests/brief_adherence.cmake                            # register it beside core.brief_adherence
```

## Complexity Tracking

None.
