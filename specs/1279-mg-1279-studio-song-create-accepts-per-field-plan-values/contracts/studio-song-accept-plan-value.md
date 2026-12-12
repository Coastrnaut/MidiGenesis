# Contract: `studio song create --accept-plan-value FIELD` (MG-1279)

- Repeatable. FIELD in {tempo, meter}. Otherwise exit 2, code `studio.usage.accept_plan_value`, message names FIELD
  and "tempo, meter"; no branch created, no provider call.
- Review step: for each conflict of the plan attempt (field, brief, plan), decision `plan_accepted` with source
  `accept_plan_value` iff FIELD named; else `brief_kept`/`default`; an unappliable plan value gives
  `brief_kept`/`invalid_plan_value`. The reviewed plan and the generation plan use the decided values.
- A named field with no conflict: no decision, warning "--accept-plan-value <field>: the plan has no <field> conflict".
- Records: flow record `plan_value_decisions`, adoption event `decisions`, result `plan.decisions`, `song status`
  `plan.decisions`.
- Flow already past generate and a flag given: exit 2, same code, nothing changed.
