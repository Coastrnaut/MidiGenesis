# Data model: MG-286

- **PromptSet** `{set: tuning|holdout, sha256, prompts[{id, text, hints{genre, tempo}}]}`.
- **BenchConfig** `{seeds = [2026, 7, 99], critiqueBudget = 24, resamples = 10000, bootstrapSeed = 20261130,
  maxPrompts = 0 (all), arms = [A0, A1, A2, A3]}`.
- **Cell** `{arm, prompt, seed, status ok|failed, error, outcomes{O1..O5 -> value|unknown}, midiSha256, notes,
  evaluations, proposals, accepted, fitnessStart, fitnessEnd, millis}`.
- **BlockedArm** `{id, description, status "blocked", reason}`.
- **ComparisonResult** `{comparison, outcome, metric, primary, pairs, excluded, meanDifference, zeros, n, wPlus,
  wMinus, p, rankBiserial, ci95, holmAdjustedP?, holmRejected?}`.
- **Report** JSON `midigenesis.comparative-benchmark` v1: config, prompt set id + sha256, arm mapping, fitness,
  cells, comparisons, holm family, blocked arms, cost {usd 0, tokens 0, network_calls 0}, limitations, disclaimer.
  Timing JSON separate: per arm total and median ms, machine note.
