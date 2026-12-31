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

Additions of 2026-12-31: `UnitOutcome.uncertain` (the caller knows that the attempt may have been processed; it is held whatever its
kind) and `UnitOutcome.earlier` (the unit's earlier attempts, oldest first; the held ones enter `heldFailures` before the last one).
`outcomeSummary(t, "song", "songs")` gives "12 songs planned, 8 kept, 1 earlier or last request may have been charged." and
`keptShareText(t)` gives "8 of 12 kept", with ", 3 of them mock" when the tally holds mock units.
`OutcomeTally.notProcessed` lists the attempts with `batch.canceled` or `batch.expired` (`sentButNotProcessed(code)` in resilience.h, the
one place that names the two codes). Their unit stands in `cancelled` or `refused_before_send`; a text must take it out of that line and
say that it was sent, that the provider did not process it, and that its highest possible cost stays booked.

## Resend rule (replaces the wording of MG-177 FR-006)

| Failure | Repeated automatically? | Held? |
|---|---|---|
| rate limit (429, not spend limit) | yes, within the policy bound and backoff | no |
| refused before sending (offline, policy, consent, credential, budget, unsupported) | no (durable policy: only `net.dns_failed` is repeated) | no |
| spend limit | no | no |
| overload 529, server error 5xx, timeout, network after sending, uncertain delivery, stream cut, cancel after sending | never | yes |
| batch item canceled or expired before it was processed (`batch.canceled`, `batch.expired`) | no | no |
| authentication, permission, not found, invalid request, refusal, malformed, context exhausted | no | no |

Held message suffix: " (held for you: it may have been processed and charged; it is sent again only if you choose to
retry)".

## Containment with MG-372

For every `FailureKind` (with sent = true): `mg::ws::classifyFailure` Ambiguous, or Paused for Overloaded ⇒ `held`;
`held` ⇒ not Transient. The two batch codes above are the one exception: they are named by code, not by kind.

## Tests

- `backlog.r8_081.ac01`: `outcome_denominator_check tally` → prints `outcome_denominator_check: OK`.
- `backlog.r8_081.ac02`: `outcome_denominator_check resend` → prints `outcome_denominator_check: OK`.
- New driver program `outcome_denominator_check` with a pass regex: add a reviewed entry to
  tests/r6/end_user_paths/honesty-reasons.json. No new CLI command, MCP tool or schema literal.
