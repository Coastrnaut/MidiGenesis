# Data model: MG-2715
StopRules: + fixedPoint (bool=false), revisionCap (optional int 1..64, <= maxIterations), freshSamples (bool=false; requires evaluationBudget).
Mock-script stop JSON: + `fixed_point`, `revision_cap`, `fresh_samples` (absent = defaults).
LoopProgress: + repeatedRevision (bool).
AnytimeRecord JSON: + `phase` ("repair" | "fresh") and `seed` (fresh only) — written only when the run enabled a new option.
LoopRun: outcome as before or "<repair>+<fresh end>"; + freshOutcome (budget_evaluations | satisfied | budget_seconds | cancelled; empty when no fresh phase). `studio auto run --stop` JSON takes the three new fields (fixed_point, revision_cap, fresh_samples).
