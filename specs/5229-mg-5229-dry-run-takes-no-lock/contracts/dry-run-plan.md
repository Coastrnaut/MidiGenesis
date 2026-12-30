# Contract: the plan of a real dry run with a share

Exit codes as before: 0 accepted, 3 refused, 2 wrong command line.

## Printed

`fullsong`, `bench` and `aisong`:

```text
real_validation fullsong --dry-run: nothing is sent
  cell ...
  run worst_usd 1.234567
  cap 40.000000 USD; what is already spent was not read, a real run checks it before its first request
  verdict: accepted
```

`production`, in place of the line with "committed" and "remaining":

```text
  hard cap 91.711733 USD, cap 40.000000; what is already spent was not read, a real run checks it before its first request
```

With a budget profile the sentence goes on: ", and whether the share is open and the keys belong to the budget profile".

## Reasons for "refused"

- `budget.over_share: the run's worst case W USD alone exceeds the cumulative cap C USD`
- `budget.over_combined: the run's worst case W USD alone exceeds the combined cap C USD`
- `budget.over_combined: the run's worst case W USD alone exceeds the budget profile's combined cap C USD`
- `budget.credit_gate: the run's worst case W USD alone exceeds the 800 USD credit gate`
- `production`: `the song's worst case W USD alone exceeds the hard cap C USD`
- the end date, the allowance and the missing price as before
