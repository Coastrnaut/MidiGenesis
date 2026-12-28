# Data model: MG-4883

Nothing new is stored.

| Item | Where | Meaning |
|---|---|---|
| `kComposeLockedCode` = `compose.locked` | `ai/ai.h` | a lock (or a window that is gone) stopped a plan request |
| `ProviderResponse::locked`, `lockedCode` | `ai/ai.h` | the message and the code of a refusal that ends the plan, for the text planner; empty otherwise |
| `ProviderChain::stateLastCheck` | `qt/provider_factory.h` | the last question for each request that brings none |

States of the job: queued, running, then `failed` with the text of [compose-locks.md](contracts/compose-locks.md); never `done` after a lock refusal.
