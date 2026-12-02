# Research: MG-585 Online-offer default policy

No new external sources are needed: this feature implements an owner decision (CLAUDE.md, "Owner amendment
2026-12-01 (Round 4, MG-585)") on top of existing, already-researched project mechanisms. MG-583 owns the Round 4
onboarding research.

## Decision 1: Policy location

- **Decision**: `mg::ai::OnlineOfferPolicy` in `include/midigenesis/ai/online_offer.h`, `src/ai/online_offer.cpp`.
- **Rationale**: the MG-486 consent rule (`consent_policy.h`) and the MG-493 failover policy already live in `src/ai`,
  which is part of `mg_core` (Qt-free, network-free); the core-only preset tests it.
- **Alternatives**: `src/shell` (UI state, but the rule is a provider rule used by CLI/MCP later too); Qt layer
  (rejected: core-only proof required by the brief).

## Decision 2: How the probe proves "no outbound connection before acceptance"

- **Decision**: reuse the MG-297 observer (`watch()`, `ProxySink`, `scrub_env`) and add a `pre-acceptance` command that
  launches the studio with `--smoke-offer-pending`.
- **Rationale**: the observer is already validated by its selftest and negative tests; the new mode only changes the
  launched command, the hold time and the verdict (state line required).
- **Alternatives**: a firewall rule or packet capture (needs administrator rights, rejected by MG-297); in-process socket
  counting (would not cover child processes).
- **Limit**: polling observer; a connection opened and closed between two 5 ms samples outside the proxy path can be
  missed (inherited MG-297 limit, recorded in the report).

## Decision 3: Automatic switches

- **Decision**: refuse every automatic provider switch (remote-to-remote and remote/loopback); the only automatic
  transition is to offline with an announcement.
- **Rationale**: owner safeguard plus MG-493, whose "switch provider" is a pause choice made by the person.

## Decision 4: Resend

- **Decision**: `mayAutoResend(outcome)` is true only for `NotSent` (nothing left the process); `Uncertain`, `Failed`
  and `Succeeded` are never resent automatically.
- **Rationale**: Round 3 rule "uncertain dispatched requests must not be silently retried" (MG-494); MG-493's
  wait-and-retry stays an explicit choice.

## Decision 5: Constitution version

- **Decision**: 2.1.0 -> 2.2.0 (MINOR: principle III expanded/redefined in one sentence while its safeguards are kept).
- **Alternatives**: MAJOR (rejected: no principle is removed; the offline core, consent and no-hidden-fallback rules
  remain).
