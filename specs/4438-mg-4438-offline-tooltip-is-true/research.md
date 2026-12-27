# Research: The tooltip of Offline says what is true (MG-4438)

## 1. What the two modes stop (read on 2026-12-23, base 70a1bfa761)

- Every connection of the studio follows a stored **Offline**, before and while it runs (`tests/governance/connection-sites.txt`). The two reasoned
  exceptions are the search for a model on this computer and the program Claude Code, which has its own check.
- A batch from the command line has no such check (`src/cli_ws/factory_host.cpp`; MG-4331 research, section 1).
- **Decision**: "The studio sends nothing" in place of "Nothing leaves this computer", and one sentence about the batch.
- **Alternatives considered**: a command line that follows the studio's mode. Declined by the lead: running batches depend on today's behaviour.

## 2. The words

- **Decision**: the words of MG-4331's sentence, shortened for a tooltip, with `factory stop` in plain letters (a tooltip has no code style).
- **Rationale**: a person who reads the tooltip and then the guide finds the same.

## 3. How the test reads a tooltip

- **Decision**: open the list, send the event that a resting pointer causes, read the tooltip that is shown.
- **Alternatives considered**: reading the stored text only. It would pass although the list shows nothing.

## 4. The page "What is sent and to whom" without an AI provider

- The page is made from the provider's settings only (`src/qt/ai_account.cpp`, privacyInputFor). It does not know whether Claude Code is turned on,
  and Claude Code has its own part on the same settings page. So its three sentences about "this computer" can be untrue.
- **Decision**: the sentences speak of the provider only, and one sentence names the two senders that the page does not cover.
- **Alternatives considered**: a page that describes Claude Code too. That is a new feature, not a correction.
