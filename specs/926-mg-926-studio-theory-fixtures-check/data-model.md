# Data model: MG-926

- **Problem list**: ordered strings (validity.py text).
- **Check result** (`mg.studio.theory_fixtures_check/1`): action (`check` | `check-definitions` | `write-manifest`),
  outcome (`pass` | `fail` | `written`), problems, problem_count, definitions_sha256, regenerated (check), self_test
  (bool), files and output (write-manifest).
