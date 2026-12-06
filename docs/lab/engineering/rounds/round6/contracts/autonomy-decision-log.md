# Contract: autonomy decision log (MG-762, R6-093)

Header `include/midigenesis/orchestration/autonomy_log.h` (mg_core, Qt-free).

```cpp
inline constexpr const char* kDecisionSchema = "mg.auto.decision/1";
inline constexpr const char* kDecisionEventKind = "auto.decision";
inline constexpr const char* kPromotionRefusedCode = "orch.auto.promotion_refused";
inline constexpr std::size_t kMaxDecisionBytes = 16384;
struct DecisionRecord { int run, seq; Json step; std::string provider; Json budget;
                        std::string workspaceRevision, prev, hash; Json body() const; };
class DecisionLog {
public:
    using Clock = std::function<ws::UtcTime()>;
    DecisionLog(ws::WorkspaceStore&, ws::IdGenerator&, Clock);
    Result<int> beginRun(const ws::SessionId&);                         // next run number (1-based)
    Status append(const ws::SessionId&, int run, const LoopStep&, std::string provider, Json budget,
                  std::string workspaceRevision = {});                  // orch.auto.log.too_large, ws.store.*
    Result<std::vector<DecisionRecord>> read(const ws::SessionId&);     // by seq
};
struct ChainCheck { bool intact = true; int firstBad = -1; int checked = 0; };
ChainCheck verifyDecisionChain(const std::vector<DecisionRecord>&);
std::vector<std::string> replayStaged(const std::vector<DecisionRecord>&, int run);
Result<ChainCheck> checkReplay(ws::WorkspaceService&, std::string_view branch, const std::vector<DecisionRecord>&, int run);
```

Event payload (JSON, at most 16 KiB): `{schema, run, seq, step, provider, budget: {evaluations, provider_requests,
cost_micros}, workspace_revision?, prev, hash}`; `hash` = sha256 hex of the payload without `hash` (sorted keys).

Loop additions: `LoopOptions::log` (DecisionLog*, optional); `LoopRun::logRun` (run number, 0 without a log);
`Status AutonomyLoop::requestPromotion(const ws::SessionId&, DecisionLog*, int run, std::string rationale)` always
fails with `orch.auto.promotion_refused` after appending a `promote` record.
