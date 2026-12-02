# Contract: connection status (MG-590)

## Core (mg_core, `include/midigenesis/ai/connection_status.h`)

```cpp
enum class ConnectionState { Offline, Connecting, Connected, Paused, Error };
enum class ConnectionCause { None, NotConnected, UserOffline, ConsentMissing, InvalidKey, RateLimited, BudgetStop, Outage, Network, Other };
std::optional<FailureConsequence> connectionConsequence(const ProviderFailure& f);  // nullopt: request-level
std::string connectionStatusText(const ConnectionStatus& s);
class ConnectionStatusMachine {
    ConnectionTransition connectRequested(ProviderKind, std::string label, std::string model);
    ConnectionTransition connected(std::string model);
    ConnectionTransition failed(const ProviderFailure& f);
    ConnectionTransition budgetStopped();
    ConnectionTransition retryRequested();   // action CheckConnection, same provider
    ConnectionTransition wentOffline();
};
```

Texts: "AI: offline", "AI: offline (your choice)", "AI: offline, consent needed for <label>", "AI: connecting to
<label>[, <model>]", "AI: connected, <label>[, <model>]", "AI: paused (<cause>), working offline", "AI: error
(<cause>), working offline". Failure announcements contain "continues offline", "nothing was resent" and "Retry".

## Widget (mg_gui, `src/gui/connection_status_indicator.h`)

`ConnectionStatusIndicator(AlertPoster post)`: object name `aiConnectionStatus`; label `aiConnectionStatusText`
(Qt::TabFocus, accessible description = text); button `aiConnectionRetry` ("Retry", Qt::StrongFocus, visible only when
Retry is available). Slots `onConnectRequested`, `onConnected`, `onFailure`, `onBudgetStopped`, `onWentOffline`,
`retry()`; signals `retryRequested(int providerKind)`, `statusChanged()`.

## Factory (mg_qtsupport)

```cpp
struct ChainOutcome { ProviderEntryPoint entry; ProviderKind kind; bool finished; bool ok; bool mockAdapter;
                      std::string model; ProviderFailure failure; };
void ProviderFactory::setOutcomeObserver(std::function<void(const ChainOutcome&)> o);  // copied into chains built later
```

Called before and after every `ProviderChain::send` (and so `complete`), on the sending thread; no URL, prompt, key or
message text beyond the typed failure (whose message is already redacted by the chain). Layer lists are unchanged.
