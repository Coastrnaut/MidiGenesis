# Contract: strict tool use (mg_core, namespace mg::ai)

```cpp
struct ToolResult { std::string toolUseId; std::string content; bool isError = false; };
struct ChatTurn { std::string role; std::string text; std::vector<ToolCall> toolCalls; std::vector<ToolResult> toolResults; };

inline constexpr int kMaxStrictTools = 20;
struct ToolOutcome { bool ok = true; std::string content; };
using ToolHandler = std::function<ToolOutcome(const Json& input)>;
struct ClientTool { ToolDefinition definition; ToolHandler handler; };
struct ToolLoopOptions { int maxIterations = 8; int maxToolCallsPerTurn = 8; int maxInvalidInputs = 2;
                         std::size_t maxResultChars = 16000; std::string correlationId; };
struct ToolLoopEvent { int iteration; std::string correlationId, toolUseId, tool; bool executed, isError; std::string note; };
struct ToolLoopResult { bool ok; std::string text; StopReason stopReason; std::string stopReasonRaw; int iterations;
                        int toolCallsExecuted; std::string correlationId; std::vector<ToolLoopEvent> log;
                        std::vector<ChatTurn> transcript; TokenUsage usage; ProviderFailure failure; };
ToolLoopResult runToolLoop(ModelProvider&, StructuredRequest, const std::vector<ClientTool>&, const ToolLoopOptions& = {});
```

Failure codes: `tool.unsupported`, `tool.definition`, `tool.schema_unsupported`, `tool.unknown`, `tool.bad_id`,
`tool.too_many_calls`, `tool.invalid_input`, `tool.protocol`, `tool.truncated`, `tool.refusal`, `tool.loop_limit`,
plus provider failure codes.

## Wire (Claude Messages)

assistant: `{"role":"assistant","content":[{"type":"text",...}?, {"type":"tool_use","id","name","input"}...]}`
user: `{"role":"user","content":[{"type":"tool_result","tool_use_id","content","is_error"?}..., {"type":"text"}?]}`
tools: `{"name","description","input_schema","strict":true}`.
