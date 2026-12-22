# Contract: MG-2472 critique loop review (include/midigenesis/orchestration/critique_loop_review.h)

```
std::vector<MissingContextItem> criticMissingContext(const Composition&);
ConstraintResolution resolveIntentConstraints(const std::vector<IntentConstraint>&);
std::vector<RejectedRound> rejectedRoundHistory(const CritiqueLoopState&);
Result<ReopenedRound> reopenRejectedRound(const CritiqueLoopState&, int round, std::string_view patchBytes);
std::vector<RoundStatus> critiqueRoundStatuses(const CritiqueLoopState&);
std::vector<FalseEdit> falseChromaticEdits(const Composition& before, const Composition& after,
                                           const std::vector<StableId>& intentional, const std::string& chromaticism);
```
Errors: orch.critique.review.round (unknown round), orch.critique.review.kept (kept round), orch.critique.review.patch
(hash differs or bytes do not load as a transaction). Nothing is staged or applied.
