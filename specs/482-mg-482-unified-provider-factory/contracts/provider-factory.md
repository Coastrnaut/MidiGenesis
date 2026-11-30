# Contract: mg::qt::ProviderFactory (include/midigenesis/qt/provider_factory.h)

```cpp
namespace mg::qt {
enum class ProviderEntryPoint { StudioComposeClaude, StudioComposeLocal, ComposerSession, ProviderStudioCheck,
                                ModelsConnectionTest, SmokeTool, HybridRunTool, Test };
std::string entryPointName(ProviderEntryPoint e);

struct AdapterSpec { mg::ai::ProviderKind kind; const ClaudeConfig* claude; const LlmEndpointConfig* local; };
using AdapterBuilder = std::function<std::unique_ptr<mg::ai::ModelProvider>(const AdapterSpec&)>;
using InnerGuard = std::function<std::unique_ptr<mg::ai::ModelProvider>(mg::ai::ModelProvider& adapter)>;

struct ProviderChainOptions { /* see data-model.md */ };
struct ChainRecord { ProviderEntryPoint entry; mg::ai::ProviderKind kind; std::vector<std::string> layers; bool mockAdapter; };

class ProviderChain : public mg::ai::ModelProvider, public mg::ai::PlanProvider {
public:
    std::string name() const override;          // the adapter's name (decorators pass through)
    bool isMock() const override;
    mg::ai::ProviderCapabilities capabilities() const override;
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;  // never throws
    void cancel() override;
    mg::ai::ProviderResponse complete(const std::string& system, const std::string& user) override;  // = OpenAiCompatibleProvider::complete semantics
    const std::vector<std::string>& layers() const;
    ProviderEntryPoint entry() const;
    mg::ai::ModelProvider& adapter();
    const mg::ai::BudgetLedger& budgetLedger() const;
    const mg::ai::SessionAudit& audit() const;
    qint64 adapterElapsedMs() const;             // last OpenAI-compatible exchange; else measured wall time of the last send
};

class ProviderFactory {
public:
    ProviderFactory();                                         // real adapters
    void setAdapterBuilder(AdapterBuilder b);                  // test seam; empty restores real adapters
    void setObserver(std::function<void(const ChainRecord&)> o);  // called under a mutex
    Result<std::unique_ptr<ProviderChain>> build(ProviderChainOptions o) const;  // no I/O, thread-safe
};
}
```

Guarantees:
1. `build` performs no I/O and creates no network object. An adapter is constructed, then inspected for `requiresConsent`.
2. A refusal returns a typed error. Every layer constructed so far is destroyed, and nothing is sent.
3. A request that fails validation returns `request.invalid` / `request.unsupported` before any other layer sees it.
4. A response whose tool calls fail `validateToolCalls` is returned as `provider.malformed` (MalformedResponse).
