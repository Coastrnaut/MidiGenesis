# Research: MG-5143

- `src/cli/main.cpp`, `fitSetup`: without `keyDeclared` it takes `analysis::estimateKey(score).key`. That function returns C major for no notes and the first of tied keys (`legacyKey`).
- `KeyEstimateResult` has `defined`, `reason`, `tied`, `tiedKeys`. C, E and G sharp in equal lengths tie C, E and A flat major (`findings_check`, K-tie).
- Both commands use `fitSetup`. Alternative: a warning. Rejected: the ledger says refuse.
