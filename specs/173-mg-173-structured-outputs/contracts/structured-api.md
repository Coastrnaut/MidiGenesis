# Contract: structured outputs (mg_core, namespace mg::ai)

```cpp
struct SchemaViolation { std::string path; std::string message; };
struct SchemaLimits { int maxDepth = 32; std::size_t maxNodes = 100000; int maxRefDepth = 16; };
std::optional<SchemaViolation> validateJsonSchema(const Json& value, const Json& schema, const SchemaLimits& = {});
Json normaliseEnumCase(const Json& value, const Json& schema);          // documented provider casing caveat

struct ProviderSchemaReport { bool ok = true; std::vector<std::string> problems; int optionalParameters = 0; int unionParameters = 0; };
ProviderSchemaReport checkProviderSchema(const Json& schema);           // documented provider subset + limits (24 optional, 16 unions)

struct StructuredOptions { int maxAttempts = 2; std::size_t maxReplyBytes = 256 * 1024; int maxDepth = 32;
                           std::size_t maxNodes = 100000; std::size_t repairExcerptChars = 2000; };
Result<Json> parseStructuredReply(const std::string& text, bool constrained, const StructuredOptions&);
using SemanticValidator = std::function<std::optional<std::string>(const Json&)>;  // nullopt = valid
struct StructuredResult { bool ok = false; Json value; int attempts = 0; bool constrained = false;
                          std::vector<std::string> failures; ProviderFailure failure; StructuredResponse last; };
StructuredResult requestStructured(ModelProvider& p, StructuredRequest req, const Json& schema,
                                   const SemanticValidator& semantic, const StructuredOptions& = {});

Json planOutputSchema();
Result<SongPlan> requestPlanStructured(ModelProvider& p, const std::string& prompt, const StructuredOptions& = {},
                                       StructuredResult* report = nullptr);
// Offline planner on any failure (never another remote provider); report note names the failure.
Result<SongPlan> planWithStructuredFallback(ModelProvider* p, const std::string& prompt, std::uint64_t seed,
                                            FallbackReport* report = nullptr, const StructuredOptions& = {});
```

Wire (Claude, MG-168 `buildMessagesBody`): `"output_config":{"format":{"type":"json_schema","schema":<planOutputSchema()>}}`.
