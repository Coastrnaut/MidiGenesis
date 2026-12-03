# Contract: pairwise judge (core API and CLI)

## Core (`midigenesis/orchestration/pairwise_judge.h`, namespace `mg::orch`)

```cpp
Result<JudgeSet> parseJudgeSet(std::string_view text);
JudgeLabels judgeLabels(std::string_view pairId, JudgeOrder order, std::uint64_t seed = 0);
ai::StructuredRequest judgeRequest(const JudgePair&, JudgeOrder, const JudgeLabels&, std::string model = {}, int maxTokens = 600);
OrderVerdict checkJudgeReply(std::string_view reply, JudgeOrder, const JudgeLabels&);
PairDecision decidePair(std::string pairId, OrderVerdict first, OrderVerdict second, const JudgePolicy&);
std::vector<FlipStats> flipStatsByProvider(const std::vector<PairDecision>&, double threshold = 0.3);
Json flipReportJson(std::string_view setName, const std::vector<FlipStats>&, double threshold, const JudgePolicy&);
Result<std::vector<RecordedVerdict>> parseRecordedVerdicts(std::string_view jsonl);
Result<std::vector<PairDecision>> decisionsFromRecorded(const JudgeSet&, const std::vector<RecordedVerdict>&, const JudgePolicy&);
std::unique_ptr<ai::ModelProvider> makeMockJudge(MockJudgeKind);
class PairwiseJudge {  // durable, one thread
    Result<JudgeAsk> begin(const JudgePair&, JudgeOrder, const PlanProviderLabel&, const JudgePolicy&, std::string attempt = {});
    Result<PairDecision> run(ai::ModelProvider&, const JudgePair&, const JudgePolicy&);
    Result<std::vector<PairDecision>> runSet(ai::ModelProvider&, const JudgeSet&, const JudgePolicy&);
    Result<std::vector<JudgeAttemptView>> history();
    Status abandon(std::string_view attempt);
};
```

Guarantees: request event committed before `run` calls `send`; result event committed before `run` returns; a
provider failure on the first order sends nothing more; `run` refuses `orch.judge.uncertain` when the pair has an
attempt without result; read-only workspace -> `ws.service.read_only`, nothing sent; the core never constructs a
network provider.

Prompt (system): compares two versions from measured facts, has not heard them and must not claim to, labels and order
are arbitrary, judge order (hook, melody-chord fit, melodic shape bands, section contrast, register clarity), band
equality rule, reply with one `mg.lab.judge/1` JSON object only. User turn: `Brief:`, `Version <L1>:` facts,
`Version <L2>:` facts, `Reply with the verdict JSON only.`

Verdict contract `mg.lab.judge/1`: object with `schema`, `evidence` {label1: [1..5 strings <= 120], label2: same},
`verdict` (label1 | label2 | "tie"), `confidence` (low|medium|high), `decisive_fact` (string <= 120). The reply may
be wrapped in one fenced ```json block; anything else is invalid.

## CLI

```
midigenesis judge flip --set SET.json (--mock KIND[,KIND...] | --verdicts FILE.jsonl) [--policy tie|escalate]
                       [--escalate-to NAME] [--threshold X] [--seed N] [--text]
```
KIND: consistent | first_position | second_position | mixed | malformed | all. Output: `mg.judge.flip/1` JSON on
stdout: `{schema, set, synthetic_set, pairs_in_set, policy, escalate_to, threshold, note, providers:[FlipStats...], decisions:[...]}`.
With `--text`: a header line `set NAME synthetic=B pairs=N policy=P threshold=X`, one line per provider
(`PROVIDER mock=B pairs= valid= flips= ties= escalations= winners= invalid= provider_failed= uncertain= flip_rate=
first_position_rate= usable=`, rates with 3 decimals or `unknown`) and a note that mock rows are not model results. The note
states that mock rows are not model results. Exit: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation. Never contacts a model.

## Qt

`ProviderEntryPoint::PairwiseJudge` -> `entryPointName` "pairwise_judge". A real judge chain is built with
`ProviderFactory::build` like any other entry point (consent required for Claude).
