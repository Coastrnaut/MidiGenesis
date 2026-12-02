# Contract: start screen (MG-586)

## Qt-free (`include/midigenesis/shell/start_screen.h`, mg_core)

```cpp
namespace mg::shell {
inline constexpr std::string_view kStartDontShowKey = "ui/startScreen/dontShowAgain";
inline constexpr std::string_view kStartRecentKey = "ui/startScreen/recent";
inline constexpr std::size_t kMaxRecentSongs = 8;
inline constexpr int kMaxActionsToCompose = 3;

struct StartScreenContext { bool songOpen = false; bool dontShowAgain = false; bool smoke = false; };
bool shouldShowStartScreen(const StartScreenContext& c);
bool parseDontShow(std::string_view v);           // exact "true" only
std::string_view dontShowText(bool v);            // "true" | "false"

struct RecentSong { std::string location; std::string name; };
class RecentSongs {
public:
    static RecentSongs decode(std::string_view text);  // damaged lines dropped, deduped, capped
    std::string encode() const;                        // newline-joined
    void add(std::string_view location);               // to the front, dedupe case-insensitive, cap
    const std::vector<RecentSong>& entries() const;
};
std::string recentName(std::string_view location);

struct StartItem { std::string id, label, description; char mnemonic; bool recommended; };
std::vector<StartItem> startItems();   // compose_ai, compose_offline, open_recent

std::string connectionStateText(mg::ai::OfferMode m, std::string_view provider, bool mock,
                                std::string_view lastAnnouncement);

class ActionJourney {
public:
    void act(std::string label);
    void reachedComposing();
    int actionsToComposing() const;   // -1 when not reached
    const std::vector<std::string>& actions() const;
};
}
```

## Qt seam (`src/gui/ai_connection_flow.h`)

```cpp
namespace mg::gui {
struct ConnectionOutcome {
    enum class Kind { Connected, Cancelled, Failed } kind = Kind::Cancelled;
    mg::ai::ProviderTarget target;
    mg::ai::FallbackReason reason = mg::ai::FallbackReason::ConnectionFailed;
    bool consentRecorded = false;
    bool isMock = false;
};
class AiConnectionFlow {
public:
    virtual ~AiConnectionFlow() = default;
    virtual QString name() const = 0;
    // Runs the person's connection flow. MUST call policy.accept(target) before contacting anything and MUST NOT contact
    // a provider when policy.mayContact() refuses. Calls done exactly once (synchronously or later on the GUI thread).
    virtual void start(QWidget* parent, mg::ai::OnlineOfferPolicy& policy, std::function<void(const ConnectionOutcome&)> done) = 0;
};
std::unique_ptr<AiConnectionFlow> makeUnavailableConnectionFlow();  // Failed(NotConfigured), contacts nothing
}
```

## StudioShell additions

`setConnectionFlow(std::unique_ptr<AiConnectionFlow>)`, `connectionFlow()`, `onlineOffer()`,
`StartScreenDialog* openStartScreen()`, `StartScreenDialog* startScreen() const`,
`bool showStartScreenOnLaunch(bool smoke)`, `QStringList recentSongs() const`. Menu: File > Start screen...
(`actionStartScreen`).

## Dialog object names

`startScreen` (dialog), `startComposeAi`, `startComposeOffline`, `startRecentList`, `startOpenRecent`,
`startDontShow`, `startClose`, `startConnectionState`, `startAnnouncement`.
