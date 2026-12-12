# Contract: no-effect flag

report.json candidate (flagged only): `"flag": "no_effect", "sameAs": "<default candidate id>"`; `counts.noEffect`: integer.

report.md, after "Candidates that failed a check":

```
## Sampled values with no effect

- c03_drums_electronic-002 `drums_ambient_pulse` energy=0.69984 seed 1: no_effect (same fingerprint f9413db5 as the defaults, c03_drums_electronic-000)
```
or `None.`

`lab_tool no-effect ROOT`: prints `lab no-effect: c03 flags ok, planted flag-free report refused` and exits 0; exits 1
with the missing or extra flag named otherwise.
