# Research: MG-290 Research iteration

## Source review (repeat)

Register entries the recorded findings rely on were re-read in the register (not re-fetched unless new):
S033 and S063 (evaluation targets; usefulness versus metrics), S041 and S042 (metrics are not listener quality),
S087 (exploratory versus confirmatory: tuning-set results stay exploratory), S119 (known-groups reasoning), S004 and
S005 (implication-realization: reversal after large intervals, the basis of gap fill and leap recovery), S003
(expectation). One source added after live verification of its Crossref record on 2026-11-30:

- **S120** von Hippel and Huron (2000), *Why Do Skips Precede Reversals? The Effect of Tessitura on Melodic
  Structure*, Music Perception 18(1):59-85, DOI 10.2307/40285901. Used only as a competing explanation
  (register/regression) for the MG-287 finding that shuffled pitch orders raise gap fill and leap recovery.
  Bibliographic record only; no content claim beyond the title and standard citation.

`python -I scripts/research_check.py` passes with 120 sources.

## Decisions

### D1 Fix location for the inline-form defect
- **Decision**: make `gen::formTemplate` resolve a string containing `:` with `gen::parseForm`.
- **Rationale**: the planner (`src/ai/ai.cpp`) calls `gen::formTemplate(preset.form)`; the song engine
  (`song.cpp:120`) and genre profiles (`genre_profiles.cpp:314`) already apply the same `find(':')` rule, so the
  resolver now matches the rest of the code base. Template names never contain `:` (checked by the test over the
  catalogue), so named lookups are unchanged.
- **Alternatives**: change the planner call site (off limits, `src/ai`); give every profile a named template (larger
  change, alters the MG-250 catalogue).

### D2 Chord-map defect
- **Decision**: report, do not fix. `ai::SongPlan` sections carry an optional `harmony` string, but
  `ai::planFromConstraints` never fills it, and the legacy migration (`src/mgl/format.cpp`) only converts a harmony
  string that exists. A fix needs either the planner to emit preset progressions (`src/ai`) or the migration /
  compiler to synthesise a harmony block (`src/mgl`). A benchmark-side workaround (injecting harmony in
  `viaMgl`) was rejected: it would change what arms A1/A2 measure rather than fix the pipeline.

### D3 Before/after provenance
- **Decision**: before values come from the reports committed at `2b960d1`; `research_backlog.py extract` reads them
  via `git show` and the regenerated reports from the working tree, writing the iteration record. `check` verifies
  after values always and before values whenever git can read the revision.
- **Alternatives**: copy the 160 KB pre-fix report into the tree (duplication; rejected).

### D4 Checker language
- **Decision**: Python stdlib (`-I`), like `research_check.py` and `protocol_check.py`; governance CTests.

## Expected effects (stated before the re-run)

- A0/A1/A2 failed cells: 36 -> 0 (12 per arm); pairs for A1 vs A0 grow from 78 toward 90 for O3..O5.
- O1/O2 stay unknown for A1/A2 (chord map defect untouched).
- Direction of A1 vs A0 on O3 expected unchanged (the defect removed prompts, it did not bias the metric).
- Validity rank-stability section changes (it reads the benchmark); invariance, known-groups and gaming sections use
  the MG-273 reference pieces and are expected unchanged.
