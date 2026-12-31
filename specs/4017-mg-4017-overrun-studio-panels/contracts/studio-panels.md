# Contract: Role settings and Cost and tokens (MG-4017)

## Role settings (object names `roleConfigInputLimit`, `roleConfigInputLimitNote`)

- Label "Input &limit", after "Output tokens". Values 0 to 999: 0 reads "no limit", others "3 times the first request".
- Note under it: "Counts when the role uses its musical tools: each further request then sends the whole conversation again. The role stops
  before a request that would pass the limit. Answers that were already paid for stay, and the rest of its work is done offline."
- Out of range: the preview shows "the input limit of the role's tool loop must be 0 (no limit) or 1..64 times its first request" (code
  `orch.roleconfig.budget`), and Save is off.
- Offline: the field is off and 0 is saved. The typed number comes back with an online provider.

## Cost and tokens

- Last column of the attempts, "Used more than estimated":
  - "input: 1300 instead of 1000 tokens (300 more, 30%); output: 260 instead of 200 tokens (60 more, 30%)", each part only when it is over;
  - "no" when both stayed within the estimate; "not known" when the call can't be compared.
  - Percentages are whole numbers, rounded; below one "less than 1%"; none when nothing was set aside.
- Label `costOverruns` under the table, for a period with a budget:
  "Input was higher than estimated in 2 of 3 calls: at most 300 tokens more, half of them at most 4, 95% of them at most 300. Output was higher
  than estimated in 1 of 3 calls, by 60 tokens. 1 call can't be compared: it is still open, was never sent, or its tokens were not reported."
- Without a comparable call: "No call of this period can be compared with its estimate." and, if there are any, the last sentence above.
- The figures are those of `studio budget overruns --session LABEL`.
