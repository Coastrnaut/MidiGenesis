# Contract: the nine converted CTests

| CTest | Program | Arguments (from the registration) | Pass condition (unchanged) | Skip |
|---|---|---|---|---|
| governance.r6_corpus_loader | r6_corpus_loader_check | --studio-core <exe> --repo <root> --work <dir> | `corpus loader: OK` | - |
| governance.r6_corpus_census | r6_corpus_census_check | --studio-core --repo --work | `corpus census: OK` | `corpus census: SKIPPED \(local evidence not available` |
| governance.r6_critique_stored_corpus | r6_critique_stored_check | --studio-core --repo --work | `critique stored corpus: OK` | `critique stored corpus: SKIPPED \(local evidence not available` |
| governance.r6_mgl_mine_diagnostics | r6_mgl_mine_diagnostics_check | --studio-core --repo --work [--write] | exit code 0 | - |
| governance.r6_mgl_mine_diagnostics_redaction | r6_mgl_mine_diagnostics_redaction_check | --studio-core --repo --work | exit code 0 | - |
| governance.r6_holdout_unsealed | r6_holdout_unsealed_check | --midigenesis --studio-core --python --scratch <build>/r6_holdout_standin | `r6_holdout_unsealed: OK` | - |
| governance.r6_holdout_after_freeze | r6_holdout_after_freeze_check | same | `r6_holdout_after_freeze: OK` | - |
| research.r6_e13 | r6_e13_check | --midigenesis --studio-core --python [--evidence] | `r6_e13: OK` | - |
| research.r6_e13_loader_parity | r6_e13_loader_parity_check | same | `r6_e13_loader_parity: OK` | - |

- Labels, TIMEOUT, RUN_SERIAL and WORKING_DIRECTORY: as on main (governance / research, 300 s today, no RUN_SERIAL).
- Every program prints `FAIL <id>: <message>` per failed check through `mgh::Report` and its OK line only on zero
  failures; the map id of each check is a string literal in the source.
- A subprocess start failure, timeout or missing binary is a failed check with its own id, never a skip.
