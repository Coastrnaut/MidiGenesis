# Contract: reasoning verdict (include/midigenesis/ai/audit.h)

```cpp
// "" when effortSent is empty; else honoured | ignored | unknown (rules in research.md).
std::string reasoningVerdict(const std::string& effortSent, const TokenUsage& usage);
```

- `kAuditRecordOptionalFields` gains `effort_accepted`; docs/guides/privacy-security.md "Recorded fields" lists it.
- Test `backlog.r8_323.ac01`: 6 planted local calls (off/0, off/>0, off/not reported, high/>0, high/0, failure handed over),
  plus no-setting, Claude and mock calls with no field; planted fault: a record whose verdict was dropped (MG-625 behaviour
  reverted) is caught by the same expectation. Prints `r8_323_reasoning_verdict_check: OK`.
