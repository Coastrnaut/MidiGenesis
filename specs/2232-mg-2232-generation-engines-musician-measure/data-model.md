# Data model: MG-2232

**Record of a part**: metadata entry `engines.bars.<track id>`. Bars count from 1, both ends included, in order, without overlap.

- `1-4=bass_root_fifth;5-8=bass_walking`: these bars; no engine is known for others. Written by the plan tools.
- `plan;5-8=bass_walking`: as the plan says, except these bars. Written when bars are regenerated outside the plan tools. The next plan tool writes the first form.
- No entry: as the plan says. An entry that says the same as the plan is removed.

**In the overview** (`score.summary`, for each track): `engines`: a list of `engine` and `bars` (`from`, `to`). Only there when more than one engine wrote the part, or when the one that did is not the engine named
for the part.

**Which bars a regeneration counts for**: every bar in which the engine was allowed to write, also when single locked notes stay in it. Only a bar that is locked as a whole keeps its engine.
