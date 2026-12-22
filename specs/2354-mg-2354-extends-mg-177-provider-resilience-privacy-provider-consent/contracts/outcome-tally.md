# Contract: outcome tally and held mark (MG-2354)

```cpp
namespace mg::ai {
enum class OutcomeGroup { MusicKept, AnsweredNoMusic, UncertainHeld, RefusedBeforeSend, Cancelled, NotAttempted };
std::string outcomeGroupName(OutcomeGroup g);            // music_kept | answered_no_music | ... | not_attempted
bool possiblyProcessed(const ProviderFailure& f);        // resilience.h; pure
OutcomeGroup classifyUnitOutcome(const UnitOutcome& u);  // research.md R2
Result<OutcomeTally> tallyOutcomes(const std::vector<std::string>& planned, const std::vector<UnitOutcome>& outcomes);
Result<OutcomeTally> tallyBatch(const BatchCollected& c, const std::vector<std::string>& planned,
                                const std::function<bool(const BatchItemOutcome&)>& musicStored);
}
```

## Resend rule (replaces the wording of MG-177 FR-006)

| Failure | Repeated automatically? | Held? |
|---|---|---|
| rate limit (429, not spend limit) | yes, within the policy bound and backoff | no |
| refused before sending (offline, policy, consent, credential, budget, unsupported) | no (durable policy: only `net.dns_failed` is repeated) | no |
| spend limit | no | no |
| overload 529, server error 5xx, timeout, network after sending, uncertain delivery, stream cut, cancel after sending | never | yes |
| authentication, permission, not found, invalid request, refusal, malformed, context exhausted | no | no |

Held message suffix: " (held for you: it may have been processed and charged; it is sent again only if you choose to
retry)".

## Containment with MG-372

For every `FailureKind` (with sent = true): `mg::ws::classifyFailure` Ambiguous, or Paused for Overloaded ⇒ `held`;
`held` ⇒ not Transient.

## Tests

- `backlog.r8_081.ac01`: `outcome_denominator_check tally` → prints `outcome_denominator_check: OK`.
- `backlog.r8_081.ac02`: `outcome_denominator_check resend` → prints `outcome_denominator_check: OK`.
- New driver program `outcome_denominator_check` with a pass regex: add a reviewed entry to
  tests/r6/end_user_paths/honesty-reasons.json. No new CLI command, MCP tool or schema literal.
