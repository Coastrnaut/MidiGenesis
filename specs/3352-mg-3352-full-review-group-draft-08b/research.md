# Research: MG-3352

## R1 Where the render result is known
- Decision: after `compilePlan` commits and `svc.snapshot(draft)` returns the head; the note count of
  `head->envelope.score` decides.
- Rationale: that is the song that is saved and exported; the count needs no new compiler code.
- Alternatives: count before the commit (would leave a committed empty song unexplained); refuse the commit (changes
  the draft history of runs that succeed today only by accident, and hides the saved revision).

## R2 The no-notes fixture
- Decision: a local-model mock (`Host::localModel`) answers a generation plan with one track whose part has no notes;
  T001 confirms with `mgl validate` that the compiler accepts it. If the compiler refuses an empty part, that refusal
  is the US2 case ("compile refused"), and the no-notes case uses a part of one bar of rest.
- Alternatives: a test switch that clears notes after compile (tests a state the product never reaches).

## R3 The planted write error
- Decision: the existing test switch `Host::exportFaults.outputSave` (MG-1282), passed to `writeOutput` as
  `OutputSave`; it fails the write with `studio.io.output` (exit 3) and keeps the original.
- Alternatives: a missing folder (may be checked before anything is saved, so it would not reach the export stage).

## R4 Recover commands
- Decision: two lines, printed only: resume with `--until generate --plan-out FILE`, then `midigenesis mgl compile
  FILE --out FILE.mid`. Both are offline.
- Alternatives: run the compile automatically (a second action the person did not ask for).
