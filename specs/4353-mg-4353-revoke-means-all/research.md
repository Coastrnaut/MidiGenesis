# Research: Revoke withdraws every consent, and a new yes works again (MG-4353)

Read on 2026-12-23 at base 02ccc5a8ff. Nothing was run; every fault is "read, not reproduced". Task T001 reproduces them first.

## 1. What Revoke all takes back today

| Consent | Stored in | Taken back by Revoke all |
|---|---|---|
| provider, address, model: "Always" | `consent-store.json` | yes (`src/qt/consent.cpp:151`) |
| the same, "this session" | memory of the window | yes (`:145`) |
| yes from very old settings | the settings file | yes (`:154-160`) |
| mock and replay of the command line | `consent-store.json` | yes |
| AI verbs with the Claude API, per song | `claude-api/projects/<song>/consent.json` | **no** |
| Claude Code, per song | `claude-cli/cli-route.json` | **no**; only by **Withdraw consent** in the AI settings (`src/gui/cli_route_settings_panel.cpp:197`) |
| approval of a song batch | `consent.json` in the batch folder | **no** |

The AI verbs with the Claude API are blocked after Revoke only because their connection also needs the provider consent. After a new yes for the
provider the old yes of each song counts again.

- **Decision**: one stored withdrawal that covers "all" (MG-4365). Each of the seven places obeys it when it reads a consent. The old entries are
  cleared as well, as far as possible; clearing is tidying, not the withdrawal.
- **Alternatives considered**: delete each of the files. Files of song batches are anywhere on the disk and can't be found, and one failed deletion
  leaves a consent.

## 2. A withdrawal that cannot be stored

- `ConsentStore::revoke` and `revokeAll` put the failure into `lastError_` (`consent.cpp:134`, `:152`). No code reads `lastError()` of this class.
  `ProviderStudio:: revokeAllConsent` (`src/gui/provider_studio.cpp:1177`) ignores it. After it `grantFor` finds the grant in the file again
  (`consent.cpp:100`).
- The panel then shows "Consent: always allowed", without a reason.
- `Withdraw consent` of Claude Code does show its error, and the window's own state is withdrawn.
- **Decision**: the withdrawal returns its result. The object that holds withdrawals (MG-4365) also remembers in this program what it could not store;
  every check asks it. A new yes for one way ends that memory for this way only.

## 3. A new yes does nothing

- A `ConsentGatedProvider` that saw a revocation refuses for ever (`consent.cpp:223`, `:232`). That is right for one connection and is tested
  (`revocationIsFinalEvenAfterRegrant`).
- The studio keeps such a connection: `chain_` and `verbChain_` (`src/gui/ai_connection.cpp:307`), keyed by model, address, limits and network
  settings. The consent is not in the key, and nothing drops the chain on a revocation. So `route()` asks, stores the yes, and hands out the dead
  chain.
- The AI verbs' session `verbApiRoute_` is kept too, and `buildVerbApiRoute` returns before it asks (`:1165`): there the person isn't even asked.
- The composer session, the status check and the generate job build a new connection each time. They are not affected.
- **Decision**: when a withdrawal is over, the studio's connection drops both kept chains and the verbs session. The next request builds new ones
  after its question.
- **Hazard**: `ConsentStore::notify` calls copies of the listeners (`:199-202`). A listener that destroys a gated provider would leave a call to a
  dead object. So the drop runs from a second kind of listener, called once after all others, and `notify` skips listeners that were removed
  meanwhile.
- **Hazard**: `revoked_` is a plain `bool` written on the window's thread and read in the worker. It becomes atomic.
- **Counts**: a new chain starts with an empty ledger, but the limits are held against the window's own count
  (`ProviderChainOptions::spendCount`, MG-4735), which every chain of the window books into and which is never reset. So a new chain
  goes on counting without a step of its own. (Changed on 2026-12-27: before MG-4735 the ledger had to be handed on.)

## 4. Running requests

- API: the gate cancels its adapter; done today. The AI verbs panel then says "cancelled: consent was revoked".
- Claude Code: a withdrawal stops nothing today. Offline does (`CliStudioRoute::stopForOffline`), with its own words and a kept whole answer.
- **Decision**: the same stop, with the reason "the consent was withdrawn".

## 5. An open paid batch at the provider

- `collectBatches` and `stopBatches` (`provider_studio.cpp:725`, `:759`) don't ask; without a consent the route answers `consent.required`
  (`src/qt/claude_batch.cpp:106`) and the person is told "is still open: consent.required". Paid answers are then out of reach by these buttons.
- **Decision**: both ask through the same question as the status check, before anything is contacted.

## 6. Decided against

- A restart hint instead of FR-008: it hides the fault.
- One confirm question before **Revoke all**: taking back must be the easiest step. A wrong click costs one yes per way.
