# Data model: MG-3987

Nothing new is stored.

| Name | Meaning |
|---|---|
| fields without effect | keys of the stored plan form (`mg.plan.draft/1`), in the order of the editor's form: `brief.prompt`, `brief.genre`, `brief.mood`, `brief.targetSeconds`, `brief.instruments`, `brief.constraints`, `songKinds`, `sectionKinds` |
| measure | what the editor returned right after it was filled from the AI plan's stored draft, with that plan's attempt id |

A field is changed when its value in the stored form of the measure differs from its value in the stored form of the present content. The stored form sorts the kinds, so ticking a box off and on again is no change.

`brief.layers` and `brief.tuning` are neither: approval takes them from the AI's plan, whatever the editor returns.
