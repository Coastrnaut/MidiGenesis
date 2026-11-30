# Data Model: MG-219 Critique iteration

## IterationOptions

maxRounds 3 (1..8); margin 0.01 (finite, >= 0); patience 1 (1..3); critic (MG-216 CriticOptions); revision (MG-217
RevisionRequest; candidatesPerFinding 1..8, default 2); provider (null = offline), model; maxProviderCalls 2 (0..8);
maxOutputTokens 2048 (0..16384); maxMillis 0 (0..600000, 0 = none); seed 1.

## IterationMeasure

findings (count), load (sum |deviation|), unknowns (count), revision (content revision).

## IterationRound

index (1-based); before, after (IterationMeasure); findingId, metric, track, bar, bars, seed; deviationBefore,
deviationAfter; objectiveBefore/After maps; notesAdded/Removed/Modified; transaction; accepted; reason.

## IterationResult

rounds; acceptedRounds (indices); stop (max_rounds | stagnation | no_findings | no_candidate | budget | time |
cancelled); initial, final (IterationMeasure); providerCalls, outputTokens; basis (honest statement); error
(orch.iter.bad_request); provenance list; base sequence and revision. No project copies are kept: a rollback
proposal replays the recorded transactions of the accepted rounds and verifies the recorded revision by dry run.

## Errors

orch.iter.bad_request, orch.iter.bad_round, orch.iter.not_reproducible.
