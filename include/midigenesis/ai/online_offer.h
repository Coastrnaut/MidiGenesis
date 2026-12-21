#pragma once
// Online-offer default policy (MG-585, owner amendment 2026-12-01). Pure C++20 in the composition core (no Qt, no
// network, no I/O). The studio offers AI generation first and falls back to offline; this object is the single rule
// behind that default:
//   - nothing is contacted before the person accepts the AI offer in this session for one named provider, and the
//     consent the MG-486 rule requires for that provider is recorded (a stored "ai" choice never allows contact by
//     itself: reopening cannot trigger requests);
//   - every move to offline produces exactly one announcement (reason id, message, retry hint), never a silent switch;
//   - an automatic switch to another provider (remote or loopback) is refused; only the person can switch, with the new
//     provider's consent;
//   - only a request that never left the process may be resent automatically; uncertain requests never are.
// Announcements and the stored choice hold no keys, e-mail addresses or prompt text.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// The person's answer to the offer, stored per user (settings key below).
enum class OfferChoice { Undecided, Ai, Offline };
std::string_view offerChoiceText(OfferChoice c);   // "undecided" | "ai" | "offline"
OfferChoice parseOfferChoice(std::string_view v);  // exact text; anything else (damaged, other case) -> Undecided
inline constexpr std::string_view kOfferChoiceSettingKey = "ai/onlineOffer/choice";

// Session state (never stored).
enum class OfferMode { Offered, Accepted, Connected, Offline, Fallback };
std::string_view offerModeId(OfferMode m);  // offered | accepted | connected | offline | fallback

// MG-2574: ConsentDeclined - the person answered "Do not allow" at a consent prompt; nothing was sent, the AI choice is
// kept and the next AI request asks for consent again (unlike Declined, which stores the offline choice).
enum class FallbackReason { Declined, StoredOffline, ConnectionFailed, ProviderRefused, ConsentRevoked, SwitchRefused, NotConfigured,
                            ConsentDeclined };
std::string_view fallbackReasonId(FallbackReason r);  // declined | stored_offline | connection_failed | ...
inline constexpr FallbackReason kAllFallbackReasons[] = {FallbackReason::Declined,        FallbackReason::StoredOffline,
                                                         FallbackReason::ConnectionFailed, FallbackReason::ProviderRefused,
                                                         FallbackReason::ConsentRevoked,   FallbackReason::SwitchRefused,
                                                         FallbackReason::NotConfigured,   FallbackReason::ConsentDeclined};

struct ProviderTarget {
    std::string name;  // display name, e.g. "claude@api.anthropic.com" (never a key)
    ProviderKind kind = ProviderKind::Offline;
    bool remote = false;  // another computer (loopback = false)
};
bool sameTarget(const ProviderTarget& a, const ProviderTarget& b);

// allowed, or refused with code offer.not_accepted | offer.offline | offer.provider_mismatch | offer.consent_missing.
struct ContactDecision {
    bool allowed = false;
    std::string code;
};

struct FallbackAnnouncement {
    FallbackReason reason = FallbackReason::Declined;
    std::string reasonId;   // fallbackReasonId(reason)
    std::string message;    // plain language: what happened and that the studio composes offline
    std::string retryHint;  // how to use AI again
    std::string provider;   // provider display name, or empty
};

// MG-828 (R6-252): the session state recorded at the start of a connection journey (never stored).
struct OfferSnapshot {
    OfferMode mode = OfferMode::Offered;
    OfferChoice choice = OfferChoice::Undecided;
    std::optional<ProviderTarget> target;
};

enum class SwitchOrigin { Automatic, PersonChoice };
enum class RequestOutcome { NotSent, Succeeded, Failed, Uncertain };

class OnlineOfferPolicy {
public:
    // stored = the per-user choice read at start. Offline starts in Offline mode with a stored_offline announcement;
    // Undecided and Ai start in Offered mode (contact refused).
    explicit OnlineOfferPolicy(OfferChoice stored = OfferChoice::Undecided, ConsentPolicy consent = {});

    OfferMode mode() const { return mode_; }
    OfferChoice choice() const { return choice_; }  // the value to store
    bool aiRecommended() const { return choice_ != OfferChoice::Offline; }
    const std::optional<ProviderTarget>& target() const { return target_; }

    // The person accepts AI for provider p (choice becomes Ai). Errors: offer.not_a_provider (Offline kind).
    Status accept(const ProviderTarget& p);
    // The person chooses offline (choice becomes Offline): the declined announcement, unless already Offline.
    std::optional<FallbackAnnouncement> chooseOffline();
    // The accepted provider answered. Errors: offer.not_accepted (not in Accepted/Connected).
    Status connected();
    // AI could not be used: from Offered (AI asked for from the offer, e.g. not_configured), Accepted or Connected
    // moves to Fallback with one announcement. A repeated identical reason while already in Fallback adds none; a new
    // reason is announced. Ignored (nullopt) in Offline: the person already chose offline.
    std::optional<FallbackAnnouncement> fallback(FallbackReason r);
    // consentRecorded: a grant exists for p (MG-171 store). Consent is only needed when mg::ai::consentRequired says so.
    ContactDecision mayContact(const ProviderTarget& p, bool consentRecorded) const;
    // Automatic: always refused (offer.switch_refused) and, when a provider was in use, Fallback(switch_refused).
    // PersonChoice: offer.consent_missing when the new provider needs consent that is not recorded, else the target
    // becomes `to` (mode Accepted).
    Status requestSwitch(const ProviderTarget& to, SwitchOrigin origin, bool consentRecordedForNew);
    // MG-828 (R6-252): the state to restore when the person withdraws from a connection journey.
    OfferSnapshot snapshot() const;
    // The person cancelled the journey before anything connected: mode, choice and target return to `before`, without
    // an announcement (nothing moved to offline; the person only took back an acceptance). Allowed only while the
    // journey's acceptance is pending (mode Accepted). Errors: offer.not_accepted (Connected, Fallback, Offline or
    // Offered: those have their own outcome or nothing to withdraw), offer.invalid_snapshot (`before` is Accepted or
    // Connected without a target). A refusal changes nothing.
    Status withdraw(const OfferSnapshot& before);
    // True only for NotSent: nothing left the process. Uncertain, Failed and Succeeded are never resent automatically.
    static bool mayAutoResend(RequestOutcome o);

    const std::vector<FallbackAnnouncement>& announcements() const { return announcements_; }
    // "online-offer: mode=<id> contact=<allowed|refused> reason=<code|none>" (contact for the current target, consent
    // assumed absent: the line never claims more than the policy alone allows).
    std::string stateLine() const;

private:
    ConsentPolicy consent_;
    OfferChoice choice_ = OfferChoice::Undecided;
    OfferMode mode_ = OfferMode::Offered;
    std::optional<ProviderTarget> target_;
    std::vector<FallbackAnnouncement> announcements_;
    FallbackAnnouncement& announce(FallbackReason r);
};

}  // namespace mg::ai
