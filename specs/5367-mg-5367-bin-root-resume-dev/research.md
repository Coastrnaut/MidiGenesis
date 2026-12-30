# Research: MG-5367

## R1. What happens today

- **Decision**: refuse after the shared preflight and before plan.json is read.
- **Rationale**: read in `runall.cpp` and `run_preflight.cpp`: the preflight of a resume checks that the journal's records
  are whole, not which kind of run wrote them. `Journal::reuse` compares the inputs (registry and plan) and the output
  hashes; neither holds the build. So a finished development entry is kept and summary.json says `registered`.
- **Alternatives considered**: a check inside the preflight. Refused: the preflight also serves single entries, and its
  answers are a contract of their own.

## R2. Can a registered run write a development mark itself?

- **Decision**: no, so one mark is enough.
- **Rationale**: an entry gets `dry` only without `--bin-root`, or with `--dry-run` or `--mock` (run.cpp). `run-all` passes
  neither of the two to its entries. selfcheck.json is the exception (MG-5366, R3) and doesn't count.

## R3. A folder without marks

- **Decision**: it is resumed.
- **Rationale**: a registered run from before MG-5366 whose unfinished entry left only a log has no mark there; it must
  go on (spec, US3). What stays possible is named in the spec's Assumptions.

## R4. Mixed folders

- **Decision**: one message for both resumes, with one file of each kind.
- **Rationale**: after MG-5366 and this feature neither resume is allowed, so "resume it with the other programs" is wrong.
- **Alternatives considered**: allow the registered resume when only an unfinished entry says development. Refused: a
  longer rule for a case that hardly happens.
