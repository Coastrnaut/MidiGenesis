# Contract: the plan of a real dry run with a share

Exit codes as before: 0 accepted, 3 refused, 2 wrong command line.

## Printed

`fullsong`, `bench` and `aisong`:

```text
real_validation fullsong --dry-run: nothing is sent
  cell ...
  run worst_usd 1.234567
  cap 40.000000 USD; what is already spent was not read, a real run checks it before its first request
  verdict: accepted (what is already spent was not checked)
```

`production`, in place of the line with "committed" and "remaining":

```text
  hard cap 91.711733 USD, cap 40.000000; what is already spent was not read, a real run checks it before its first request
```

and, for its limits that depend on the money left:

```text
  run allowance at most 3.000000 USD, stop line (80%) at most 2.400000 USD; less when less is left in the share
  Claude worst case: song ..., album bible ... (included: fits under the stop line and the hard cap, if enough is left in the share)
```

`--out` holds a run (exit 2, nothing written): `real.out_holds_run: FOLDER holds the FILE of a run; nothing was written. Name another --out folder for the dry run.`

With a budget profile the sentence goes on: ", and whether the share is open and the keys belong to the budget profile".

## Reasons for "refused"

- `budget.over_share: the run's worst case W USD alone exceeds the cumulative cap C USD`
- `budget.over_combined: the run's worst case W USD alone exceeds the combined cap C USD`
- `budget.over_combined: the run's worst case W USD alone exceeds the budget profile's combined cap C USD`
- `budget.credit_gate: the run's worst case W USD alone exceeds the 800 USD credit gate`
- `production`: the same reasons for the cap, the cap over all shares and the profile's cap; the 80% stop line as before
- the end date and the allowance, for all four commands with the texts that `fullsong` had; the missing price as before
