# Contract: online-offer policy (MG-585)

## C++ (mg_core, `include/midigenesis/ai/online_offer.h`)

```cpp
namespace mg::ai {
enum class OfferChoice { Undecided, Ai, Offline };
std::string_view offerChoiceText(OfferChoice);       // undecided | ai | offline
OfferChoice parseOfferChoice(std::string_view);      // exact; anything else -> Undecided
inline constexpr std::string_view kOfferChoiceSettingKey = "ai/onlineOffer/choice";

enum class OfferMode { Offered, Accepted, Connected, Offline, Fallback };
std::string_view offerModeId(OfferMode);

enum class FallbackReason { Declined, StoredOffline, ConnectionFailed, ProviderRefused, ConsentRevoked,
                            SwitchRefused, NotConfigured };
std::string_view fallbackReasonId(FallbackReason);

struct ProviderTarget { std::string name; ProviderKind kind = ProviderKind::Offline; bool remote = false; };
struct ContactDecision { bool allowed = false; std::string code; };
struct FallbackAnnouncement { FallbackReason reason; std::string reasonId, message, retryHint, provider; };
enum class SwitchOrigin { Automatic, PersonChoice };
enum class RequestOutcome { NotSent, Succeeded, Failed, Uncertain };

class OnlineOfferPolicy {
public:
    explicit OnlineOfferPolicy(OfferChoice stored = OfferChoice::Undecided, ConsentPolicy consent = {});
    OfferMode mode() const;
    OfferChoice choice() const;                 // value to persist
    bool aiRecommended() const;                 // true unless the stored/current choice is Offline
    const std::optional<ProviderTarget>& target() const;
    Status accept(const ProviderTarget& p);     // errors: offer.not_a_provider
    std::optional<FallbackAnnouncement> chooseOffline();
    Status connected();                         // errors: offer.not_accepted
    std::optional<FallbackAnnouncement> fallback(FallbackReason r);
    ContactDecision mayContact(const ProviderTarget& p, bool consentRecorded) const;
    Status requestSwitch(const ProviderTarget& to, SwitchOrigin origin, bool consentRecordedForNew);
                                                // Automatic -> error offer.switch_refused + Fallback(switch_refused)
                                                // PersonChoice without required consent -> offer.consent_missing
    static bool mayAutoResend(RequestOutcome o);   // only NotSent
    const std::vector<FallbackAnnouncement>& announcements() const;
    std::string stateLine() const;              // "online-offer: mode=<id> contact=<allowed|refused> reason=<code>"
};
}
```

## Settings

`ai/onlineOffer/choice` in the per-user studio settings. Written only on an explicit person's choice (accept, choose
offline). Never written by smoke runs or tests that use the default settings.

## Studio flag

`midigenesis_studio --smoke-offer-pending`: normal window start (offer pending, nothing accepted), prints the policy
state line to stdout, exits 0 after 1.5 s. Implies the `--smoke-test` behaviours (no recovery prompt).

## Probe CLI

`python -I scripts/offline_probe.py pre-acceptance --studio EXE [--qt-bin DIR] [--timeout S] [--out JSON]`

Exit 0 and prints `pre-acceptance: NO OUTBOUND CONNECTION` when exit code 0, state line present with
`contact=refused`, 0 violations (loopback allowed) and 0 proxy attempts; exit 1 with `pre-acceptance: FAILED (...)`
otherwise; exit 2 when the observer is unavailable. Report schema `midigenesis.offline-pre-acceptance` v1.
