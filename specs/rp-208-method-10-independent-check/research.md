# Research: RP-208

## D1. Printed values without a cached PDF

- Decision: use b11's transcription of Table III (pp. 2641-2642; copy sha256 90a3a049…0f87), marked "transcribed in
  b11; PDF not cached". A re-check against a cached copy is a blocked task (the research lead may cache the PDF; this
  feature downloads nothing).
- Rationale: brief forbids download; b11 and b98 already use the same transcription; two research implementations
  reproduce 18/18 and 17/18 rows from it, which would be unlikely with a transcription error.
- Alternatives: download the PDF (forbidden); wait (rejected: the reference must be fixed before MG-1129).

## D2. Tolerance

- Decision: 0.00005 against printed four-decimal values; 0.000001 between implementations (or half a unit of MG-1129's
  last decimal). Computed now: largest method-8 and method-10 difference over matching rows 0.000049; the slip row
  0.000072.
- Alternatives: b98's 6e-5 (rejected: looser than half a unit and not stated as rounding).

## D3. Research code

- Decision: the record of truth is two implementations: b98 `newcombe()` (committed 748f80a4b) and a 40-line function
  written out in the record (sha256 of the block stated). Both written from p. 2639; neither reads stats.py, the C++ port
  or MG-1129.
- Rationale: acceptance asks for research code independent of MG-1129; commit order proves it.

## D4. MG-1129 values

- Decision: read MG-1129's committed golden file and its passing CTest log by path and commit (engineering handoff);
  research runs nothing.

## D5. RC1 text receipt

- Decision: grep `method 8` and `method 10` in manuscript.md and technical-report.md; class each line (RC1 interval,
  post-RC1 line, definition, history); count RC1 intervals labelled method 10 (acceptance 0).
