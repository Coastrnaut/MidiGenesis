# Contract: provider run record (MG-2983)

```text
struct AnswerAttempt { std::string role; int attempt; bool accepted; std::string reason, path, message; };
Json providerRunRecord(const RoutingTable& table, const ai::ProviderProfileRegistry& registry,
                       const std::vector<std::string>& sessionRoles, const std::map<std::string, std::string>& taskByRole,
                       const std::vector<RoleOutcome>& outcomes, const std::vector<AnswerAttempt>& attempts);
```

Keys as in data-model.md. Sends nothing, reads no key, writes no file; no existing record changes.
