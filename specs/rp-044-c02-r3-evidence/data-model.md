# Data model: Evidence C02-R3

Base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C02-R3** (`reasons[2]` in `lit/C02.json`): links[], contrary[], argument_note (4 sentences or fewer);
  revised_text unchanged.
- **Merged link**: all scout fields, plus `revision: 3`, `merged_from: "scout-theory" | "scout-hci"`, a `verification`
  block, and an `entailment` that begins with "Clause a:". `version` records "accepted manuscript" for repository author
  copies; `limitations` names the corpus or stimuli.
- **Clause**: a (corpus/perception marking), b (generators without position info fail), c (explicit timeline restores).
  This is a documentation tag only; no schema field is added beyond the entailment prefix.
- **Screening row / search-log line**: as in the worker brief; claim_reason C02-R3.

States: candidate → verified → merged (awaiting re-review) | dropped (logged).
