# Data model: MG-2312

## NoteDelta
added, removed, changed (counts); perTrack: (track name, added, removed, changed) in track name order.

## RefinementTraceEntry
generation, from (previous best id), to (new best id), operations (new best lineage), delta, scoreBefore, scoreAfter.

## Counterexample
bar (1-based), track, note (stable id, 0 = none), what (one line).

## RuleContract
id, statement, check (song -> counterexamples; empty = passes), repair (optional; song -> changed or not).

## Report additions
trace, verified, repaired, rejected, bestPassesRules (true without rules).
