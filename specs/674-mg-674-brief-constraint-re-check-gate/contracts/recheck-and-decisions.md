# Contract: re-check gate and plan-value decisions (MG-674)

## Re-check
- Input: brief targets (tempo, metre, key, length bars, sections), song before, song after.
- Rules: those of the MG-668 instrument score check (tempo |margin| <= 0.5 BPM; metre exact; key notes-only realised key; length |margin| <= 1 bar; sections count and bars per section).
- Output JSON: `{"fields":[{"field","status","requested","before","after"}...],"broken":[...],"refused":bool}`.
- Refusal: code `orch.recheck.broken`, message lists the broken fields in order tempo, metre, key, length, sections and ends "nothing was committed".

## Decisions
- `acceptPlanValue`: list of `tempo` | `meter`; other names -> `orch.llmplan.accept_field`.
- Decision JSON: `{"field","brief","plan","decision":"brief_kept|plan_accepted","source":"default|accept_plan_value|invalid_plan_value"}`; list in divergence order; same list in the adoption event (`decisions`) and the manifest.
- CLI: `--accept-plan-value <field>` (repeatable) on the studio song commands sets the field (MG-696).
