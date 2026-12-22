# Contract: phrase outcome record (MG-2302)

`Result<PhraseOutcome> generatePhraseWithModel(...)` (include/midigenesis/ai/ai.h). On success the outcome carries `source`,
`modelValidation` and `validationNote` per data-model.md. Unchanged: refusal on a locked track (error, no outcome), `usedModel`,
`engine` ("mock", "llm:<model>" or the fallback strategy id), `log`, and the applied notes.
