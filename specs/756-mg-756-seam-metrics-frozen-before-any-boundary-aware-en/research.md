# Research: Seam metrics (MG-756)

No NEEDS CLARIFICATION remained in the technical context. Decisions:

## R1 Boundary conventions
- Decision: measure long closing notes (>= 1.25 quarter notes), closing tonic and realised cadence at section ends,
  plus pitch, density and harmony continuity across the boundary.
- Rationale: these are the boundary marks cited for C02-R3 in docs/lab/paper/assertionoutline.md (Dai et al. 2020,
  Dai et al. 2022, van Kranenburg and Karsdorp 2020); the 1.25-beat threshold is the MTC rule's length part.
- Alternatives: only the four measures named in the ledger scope (rejected: the conventions the scope cites would not
  be measured); phrase detection inside sections (rejected: sections are the only declared real boundaries).

## R2 Cadence source
- Decision: `theory::checkCadences` (MG-753) once per song, realised report, section-derived phrase ends; per boundary
  the finding at the onset of the span holding B - 1.
- Rationale: the scope requires the realised-notes checker in the notes_only key, never an engine rule; the checker's
  own section-derived phrase end is the closing cadence of the section before B.
- Alternatives: declaring phrase ends at B (rejected: the checker would treat the first chord of the next section as
  the final chord).

## R3 Where per-boundary values appear
- Decision: the value explanation text lists them; `analyze --all` adds a structured `seams` object; the registry
  report schema is unchanged.
- Rationale: no schema change for every registry host; machine-readable per-boundary values where the scope names them.
- Alternatives: a new field in `mg.registry_report.v1` (rejected: schema change across hosts and goldens).

## R4 Freeze check in CMake
- Decision: cmake -P script with self-tests, the pattern of governance.r6_construct_levels_frozen (MG-717).
- Rationale: tooling is C++/CMake (owner 2026-12-04); engine start = `started.json` written by the first bind (MG-652).

## R5 File placement
- Decision: new `src/analysis/metric_seam.cpp` (lead decision L1, reversible) instead of `metric_form.cpp`.
- Rationale: one family per file, as for every other family.
