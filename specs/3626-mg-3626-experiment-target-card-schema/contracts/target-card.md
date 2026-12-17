# Contract: experiment target card (MG-3626)

Entry points unchanged: `midigenesis experiment <plan.json> --workspace <dir>` and the review stdio server.

## Validation refusals (message contains)
| Case | Message |
|---|---|
| guards without card | "guards need a card" |
| wrong or extra keys | "card keys: ..." |
| schema | "card.schema must be mg.card/1" |
| question mismatch | "question must equal card.question" |
| writer / unit | "card.writer must be one of ..." / "card.unit must be single or linked_group" / "card.unit linked_group needs declared groups" |
| profile without menu | "no card menu for the <p> profile yet" |
| term count / shape / menu / direction / minimum / duplicates | "one or two terms" / "needs metric, direction, minimum" / "is reported only, not a card term" / "direction must be up or down" / "minimum must be above 0" / "must be distinct" |
| lead | "card.protections.lead needs the track" / "card lead track differs from the reference lead" |
| sound | "card.sound.reason must say why no sound check is needed" / "a required sound check needs the plan objective and title" |
| guards shape | "guards: profile and sha256" |

## Run-time
- Parent checks: "card term <m> is not a known term of the parent", "is already at its clamp", "cannot move by <x>", "I1: scale_alignment needs a declared built-in key" -> `card_refused`, empty shortlist.
- Pre-scoring: "changes card-frozen fields: <f>", "refused before scoring: locked_lanes: <lane>; riff lane <lane> keeps its attack times (start frozen)" -> row invalid.
- Labels and guards: see data-model.md; all labels report-only.

Readers: the independent acceptance tool reads `card_outcome` (reader only, not part of this contract's owner).
Test: CTest `core.experiment_card`.
