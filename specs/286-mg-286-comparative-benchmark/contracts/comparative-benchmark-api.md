# Contract: mg::bench (MG-286)

```cpp
namespace mg::bench {
enum class PromptMode { Development, FinalEvaluation };
Result<PromptSet> loadPromptSet(std::string_view text, const std::string& expectedSha256, PromptMode mode);
Result<Composition> generateArm(const std::string& arm, const Prompt& p, std::uint64_t seed, const BenchConfig& c, CellRun* info);
Result<BenchReport> runBenchmark(const PromptSet& set, const BenchConfig& c, const std::atomic<bool>* cancel = nullptr);
void computeComparisons(BenchReport& r);   // comparisons, Holm family and limitations from cells
Json reportToJson(const BenchReport& r);   // deterministic
Json timingToJson(const BenchReport& r);   // wall time only
Result<BenchReport> reportFromJson(const Json& report);   // rebuild config + cells, recompute comparisons
const std::vector<BlockedArm>& blockedArms();
}
```

`BenchConfig::arms` (default A0..A3) restricts a run to a subset of offline arms for diagnostics (`--arms`); the
committed report uses all four. An exception thrown by an engine is caught per cell and recorded as a failed cell
(`bench.engine_exception: <message>`), excluded from every pair and counted in the limitations.

Errors: `bench.hash_mismatch`, `bench.sealed`, `bench.bad_prompts`, `bench.bad_config`, `bench.unknown_arm`,
`bench.cancelled`, `bench.bad_report`.

Tool: `compare_tool run [--arms A0,A1,A2,A3] [--prompts N] [--seeds 2026,7,99] [--budget 24] [--out FILE] [--timing FILE]`,
`compare_tool check REPO`, `compare_tool final-evaluation PROMPTS.json --confirm-sealed-run` (owner only).
