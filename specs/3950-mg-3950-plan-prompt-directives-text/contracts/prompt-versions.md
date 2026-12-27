# Contract: prompt versions about the four directions

1. `studio song create --plan-prompt N` takes 1 to 10; default 2. Any other value: `studio.usage.plan_prompt`, exit 2, nothing saved or sent.
2. Versions 8, 9, 10 are 5, 6, 7 with the corrected texts of the data model.
3. The plan rules of versions 8 to 10 say in rule 8, after the avoid list: "These change the notes: FOLLOW HARMONY on a THEME track (fits the
   theme to the chords), VARIATION 0..1 on an ENGINE part, DEVELOPMENT in a THEME (its repeats), ENERGY a TO b (the loudness rises or falls).
   FOLLOW TRACK and FOLLOW on ENGINE tracks change nothing."
4. The guide, the songwriting rules and the form part's rules no longer hold the denial. Where they or the melody part's rules say that a
   theme does not follow the chords, they add "unless its track says FOLLOW HARMONY".
5. `midigenesis mgl spec SPEC --prompt plan --prompt-version N` prints text version N, 1 or 2, default 1. Together with `--plan` the option
   chooses the rules of the check. Any other value, or the option without `--prompt plan` and without `--plan`: usage error, exit 2.
6. Text version 2 of the plan from a spec allows the four directions, asks that ENERGY a TO b starts at the energy of the spec, and forbids
   FOLLOW TRACK and FOLLOW on an ENGINE part. Finding `plan.spec.statement` is given for those two only.
7. Answers to versions 1 to 7: `plan.kit.unrealised` with today's texts. Answers to versions 8 to 10: never; `lint.directive.no_effect` names
   the uses without effect.
8. Every text registered before keeps its version, text and hash.

A sentence denies a direction when it holds one of "not rely", "not generated", "not realised", "recorded", "changes no note",
"changes nothing", "change nothing", "Do not use" and names VARIATION, DEVELOPMENT, "ENERGY ... TO", "ENERGY a TO b", or FOLLOW that is not
followed by " TRACK", " on ENGINE" or " on an ENGINE".
