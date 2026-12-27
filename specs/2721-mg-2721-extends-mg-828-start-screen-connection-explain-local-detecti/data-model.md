# Data model: MG-2721
Journey step {name: offer|markers|locks|validate|cancel|spend|promote, predecessor: MG-828..834, expected: text of the
observable result}. Output: one line per step `step <name>: ok` or `step <name>: FAIL <detail>`, then
`rp178_journey_check: OK` only when all 7 are ok. With `--plant P`: `rp178_journey_check plant P: OK` only when the
journey failed at step P and at no earlier step.
