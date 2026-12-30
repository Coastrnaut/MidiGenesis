# Data model: MG-5326

`<plan>.bak`, beside the plan: the earlier plan, byte for byte.

| Moment | plan | `<plan>.bak` | project | `<project>.bak` |
|---|---|---|---|---|
| before | P0 | B or none | S0 | C or none |
| saved, P1 differs from P0 | P1 | P0 | S1 | S0 |
| saved, P1 equals P0 | P0 | B or none | S1 | S0 |
| saved, no plan before | P1 | B or none | S1 | S0 |
| plan or project fails | P0 | B or none | S0 | C or none |
| project fails and the plan can't be put back | P1 | P0 | S0 | C or none |
| stopped after the copy and before the plan is replaced, or while a failed save puts the files back | P0 | P0 | S0 | C, or S0 when the project's copy was made |
| stopped between plan and project | P1 | P0 | S0 | C or none |
| ... and finished by the next command | P1 | P0 | S1 | S0 |
