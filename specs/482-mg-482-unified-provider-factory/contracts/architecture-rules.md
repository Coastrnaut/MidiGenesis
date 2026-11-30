# Contract: construct rules in docs/architecture/dependency-rules.json

```json
"construct_rules": [
  { "id": "provider-adapter-factory-only", "adr": "0007-unified-provider-factory",
    "paths": ["src", "tests/tools"],
    "allow": ["src/qt/provider_factory.cpp", "src/qt/claude.cpp", "src/qt/llm.cpp"],
    "patterns": [ declaration, temporary/brace construction, new, make_shared/make_unique of ClaudeMessagesProvider|OpenAiCompatibleProvider ] },
  { "id": "network-objects-transport-only", "adr": "0007-unified-provider-factory",
    "paths": ["src", "include", "tests/tools"],
    "allow": ["src/qt/llm.cpp"],
    "patterns": [ "\\bQ(?:NetworkAccessManager|NetworkRequest|NetworkReply|TcpSocket|SslSocket|UdpSocket|LocalSocket)\\b" ] }
]
```

Output on violation: `ARCH <rule-id> <relative/path>:<line> <matched text>`, exit 1. Matching runs on code with comments and
string literals removed (`strip_code`). Paths that do not exist are inert. The ADR must list each rule id under `## Rules`.
