# Research: MG-2708

## Where the notes "before" come from

- Decision: the given song, else the plan before the fix when it compiles, else "not available".
- Rationale: most fixable problems are errors, so the plan before the fix usually has no notes; the song it will replace has.
- Alternatives considered: a compile that skips the wrong statement (invents music nobody wrote).

## How locks are checked

- Decision: compile over the song, then the lock check that guards saving (MG-3558).
- Rationale: one rule for preview and save.
- Alternatives considered: a second comparison of locked notes (two rules that can differ).

## How a counterexample gets its type

- Decision: the stage of its code in the diagnostic registry (MG-735); `lint` for lint findings; `rule` for planner rules that are not in the
  registry.
- Rationale: the registry is complete and tested, so a new code gets its type without a second table.
- Alternatives considered: a hand-made list of types (would have to be kept by hand).

## How statements are found in a plan that does not parse

- Decision: a statement starts at a first word on a line outside every block; comments and strings are skipped by the language's own line
  reader.
- Rationale: a repair turn is needed most when the plan does not parse.
- Alternatives considered: statements from the parsed plan only (empty keep list in the main case).

## What is known about counterexamples in repair turns

- Work on program repair with language models reports that a located, typed failure helps more than a bare code (sources of MG-751, claims
  C03-R3 and C05-R1 in the project's register). That was not measured here for this block, so the option stays off.
