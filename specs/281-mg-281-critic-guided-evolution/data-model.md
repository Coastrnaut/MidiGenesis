# Data model: MG-281

- **CritiqueFinding**: id (non-empty, unique, <= 64 chars), area (melody|rhythm|harmony|arrangement|expression), track (-1 or index), startBar (>= 0), bars (>= 1), severity [0,1], metric (optional registered id), text (<= 500 chars).
- **Critique**: schema `midigenesis.critique`, version 1, source (offline|mock|model), provider, model, findings (0..64).
- **LocalizedOperator**: findingId, target (MG-277 MutationTarget), ops (catalog ids), weight (= severity).
- **FindingRejection**: findingId, reason (bad_region|locked|no_operator|zero_severity), detail.
- **SearchRun**: arm (guided|random), seed, initial, final, improvement, proposals, evaluations, accepted, refused, stopReason, best composition.
- **AblationReport**: fitness label, critique source, budget, rows (seed, guided run, random run), means, wins/ties/losses, offline section vs real-provider section (status "not run" + reason unless source = model), quality disclaimer.
