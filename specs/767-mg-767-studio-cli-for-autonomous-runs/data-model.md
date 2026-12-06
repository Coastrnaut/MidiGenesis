# Data model (MG-767)

- AutoRunRequest: project, brief (file), plan (file) xor mock_script (file), provider offline|mock, budget
  {evaluations >= 1 optional, requests 0..10,000, seconds 1..604,800, cost_micros = 0}, stop {patience >= 1,
  margin >= 0, max_iterations 1..64}, arm, n 1..64, seed >= 0.
- AutoRunResult: see contract; deterministic for identical inputs.
- run_end decision record (MG-762 schema, step kind `run_end`): outcome, arm, anytime points, fault counts, state check.
