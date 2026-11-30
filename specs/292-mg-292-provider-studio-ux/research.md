# Research: MG-292 Provider studio UX

Sources: S072 (Anthropic API and data retention) and S074 (Anthropic pricing), both already in the register
and mapped to MG-292. No new external source was needed (IDs from S130 were reserved; none used).

## R1 - Proving "no background network"
- Decision: process-wide atomic counters (transport attempts, host lookups, network objects) incremented in the
  single guarded transport `guardedPostJson` and in `systemHostResolver`; tests compare before/after. Plus a
  repository scan in the test that `QNetworkAccessManager` is constructed only in `src/qt/llm.cpp`, and a widget
  tree check for zero network-manager children.
- Rationale: all provider traffic goes through one function (MG-168); counting there is exhaustive for product code.
- Alternatives: OS-level socket monitoring (not portable in CTest, flaky); a proxy (would itself be network).

## R2 - Consent for local servers
- Decision: the studio asks for consent for every Local or Claude action (consentRequestFor covers both).
- Rationale: acceptance requires that every provider action needs consent; stricter is safe and reversible.
- Alternatives: adapter minimum (remote only) - rejected for the studio.

## R3 - Status check content
- Decision: one minimal fixed request, 8 output tokens, no score data, through privacy -> budget -> failover -> adapter.
- Rationale: smallest cost; exercises the real chain. S074: billed per token, so prices stay user-entered and the
  estimate is labelled; no price constants shipped.

## R4 - Cost display
- Decision: worst-case output cost per request = maxOutputTokens x output price / 1e6, labelled as an output
  estimate from the user's prices; "unknown" when no output price or the price row is for another model.
- Rationale: input size is unknown before a request; an output-only worst case avoids implying a full total.

## R5 - Transcript retention
- Decision: off by default (0 days), 1..365 when enabled; only redacted text (TranscriptStore); retention facts
  shown via retentionDisclosure (S072 restated in own words, dated).
