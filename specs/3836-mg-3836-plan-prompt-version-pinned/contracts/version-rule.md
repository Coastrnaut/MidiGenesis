# Contract: who names a plan prompt version

1. A request that belongs to a comparison, an approved batch or a record names its version. The shared default is not a name.
2. The plan-rule arms: first requests version 1, repair turn version 2. `mg.plan.rule_arms/1` keeps its fields and hashes.
3. A factory cell holds its own request text; it takes nothing from the plan prompt.
4. The studio route and the window follow the shared default unless the person names a version (`--plan-prompt`).
5. Only tests may move the shared default inside a program.
