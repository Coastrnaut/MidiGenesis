// MG-585 online-offer default policy (owner amendment 2026-12-01). See include/midigenesis/ai/online_offer.h.
#include "midigenesis/ai/online_offer.h"

namespace mg::ai {

std::string_view offerChoiceText(OfferChoice c) {
    switch (c) {
        case OfferChoice::Undecided: return "undecided";
        case OfferChoice::Ai: return "ai";
        case OfferChoice::Offline: return "offline";
    }
    return "undecided";
}

OfferChoice parseOfferChoice(std::string_view v) {
    if (v == "ai") return OfferChoice::Ai;
    if (v == "offline") return OfferChoice::Offline;
    return OfferChoice::Undecided;  // "undecided", missing, damaged, other case: offer again, contact nothing
}

std::string_view offerModeId(OfferMode m) {
    switch (m) {
        case OfferMode::Offered: return "offered";
        case OfferMode::Accepted: return "accepted";
        case OfferMode::Connected: return "connected";
        case OfferMode::Offline: return "offline";
        case OfferMode::Fallback: return "fallback";
    }
    return "offered";
}

std::string_view fallbackReasonId(FallbackReason r) {
    switch (r) {
        case FallbackReason::Declined: return "declined";
        case FallbackReason::StoredOffline: return "stored_offline";
        case FallbackReason::ConnectionFailed: return "connection_failed";
        case FallbackReason::ProviderRefused: return "provider_refused";
        case FallbackReason::ConsentRevoked: return "consent_revoked";
        case FallbackReason::SwitchRefused: return "switch_refused";
        case FallbackReason::NotConfigured: return "not_configured";
        case FallbackReason::ConsentDeclined: return "consent_declined";
    }
    return "connection_failed";
}

bool sameTarget(const ProviderTarget& a, const ProviderTarget& b) {
    return a.name == b.name && a.kind == b.kind && a.remote == b.remote;
}

namespace {
// Fixed sentences per reason: callers' free text (error details, prompts) is never copied into an announcement.
struct Words {
    const char* message;
    const char* retry;
};
Words wordsFor(FallbackReason r) {
    switch (r) {
        case FallbackReason::Declined:
            return {"You chose to compose offline. The studio uses its own algorithms and contacts no AI provider.",
                    "Choose Compose with AI on the start screen whenever you want AI generation."};
        case FallbackReason::StoredOffline:
            return {"Composing offline, as you chose earlier. No AI provider is contacted.",
                    "Choose Compose with AI on the start screen to use AI generation."};
        case FallbackReason::ConnectionFailed:
            return {"The AI provider could not be reached, so the studio continues offline with its own algorithms.",
                    "Check the connection or the provider settings, then connect again."};
        case FallbackReason::ProviderRefused:
            return {"The AI provider refused the request, so the studio continues offline with its own algorithms.",
                    "Read the provider's reason in the connection status, fix it, then connect again."};
        case FallbackReason::ConsentRevoked:
            return {"Consent for the AI provider was withdrawn, so the studio continues offline and sends nothing more.",
                    "Give consent again in the connection flow to use AI generation."};
        case FallbackReason::SwitchRefused:
            return {"Work is never moved to another AI provider automatically, so the studio continues offline.",
                    "Choose another provider yourself if you want to continue with it."};
        case FallbackReason::NotConfigured:
            return {"No AI provider is set up yet, so the studio continues offline with its own algorithms.",
                    "Connect Claude with an API key or start a local model server, then connect."};
        case FallbackReason::ConsentDeclined:
            return {"Network use was not allowed, so nothing was sent. The studio composes offline with its own algorithms.",
                    "Choose Continue offline to make the song now, or allow network use the next time you ask for AI."};
    }
    return {"The studio continues offline.", "Connect again to use AI generation."};
}
bool inUse(OfferMode m) { return m == OfferMode::Accepted || m == OfferMode::Connected; }
}  // namespace

OnlineOfferPolicy::OnlineOfferPolicy(OfferChoice stored, ConsentPolicy consent) : consent_(consent), choice_(stored) {
    if (stored == OfferChoice::Offline) {
        mode_ = OfferMode::Offline;
        (void)announce(FallbackReason::StoredOffline);
    }
}

FallbackAnnouncement& OnlineOfferPolicy::announce(FallbackReason r) {
    const Words w = wordsFor(r);
    FallbackAnnouncement a;
    a.reason = r;
    a.reasonId = std::string(fallbackReasonId(r));
    a.message = w.message;
    a.retryHint = w.retry;
    if (target_) a.provider = target_->name;
    announcements_.push_back(std::move(a));
    return announcements_.back();
}

Status OnlineOfferPolicy::accept(const ProviderTarget& p) {
    if (p.kind == ProviderKind::Offline)
        return Status::fail("offer.not_a_provider", "offline composing is not an AI provider; choose offline instead");
    target_ = p;
    choice_ = OfferChoice::Ai;
    mode_ = OfferMode::Accepted;
    return okStatus();
}

std::optional<FallbackAnnouncement> OnlineOfferPolicy::chooseOffline() {
    choice_ = OfferChoice::Offline;
    if (mode_ == OfferMode::Offline) return std::nullopt;  // already offline and announced
    mode_ = OfferMode::Offline;
    return announce(FallbackReason::Declined);
}

Status OnlineOfferPolicy::connected() {
    if (!inUse(mode_)) return Status::fail("offer.not_accepted", "no AI provider was accepted in this session");
    mode_ = OfferMode::Connected;
    return okStatus();
}

std::optional<FallbackAnnouncement> OnlineOfferPolicy::fallback(FallbackReason r) {
    if (inUse(mode_) || mode_ == OfferMode::Offered) {
        mode_ = OfferMode::Fallback;
        return announce(r);
    }
    if (mode_ == OfferMode::Fallback && (announcements_.empty() || announcements_.back().reason != r)) return announce(r);
    return std::nullopt;  // Offline: the person chose it; Fallback with the same reason: already announced
}

ContactDecision OnlineOfferPolicy::mayContact(const ProviderTarget& p, bool consentRecorded) const {
    if (mode_ == OfferMode::Offline || mode_ == OfferMode::Fallback) return {false, "offer.offline"};
    if (mode_ == OfferMode::Offered) return {false, "offer.not_accepted"};
    if (!target_ || !sameTarget(*target_, p)) return {false, "offer.provider_mismatch"};
    if (consentRequired(p.kind, p.remote, consent_) && !consentRecorded) return {false, "offer.consent_missing"};
    return {true, ""};
}

Status OnlineOfferPolicy::requestSwitch(const ProviderTarget& to, SwitchOrigin origin, bool consentRecordedForNew) {
    if (origin == SwitchOrigin::Automatic) {
        if (inUse(mode_)) {
            mode_ = OfferMode::Fallback;
            (void)announce(FallbackReason::SwitchRefused);
        }
        return Status::fail("offer.switch_refused", "work is never moved to another provider automatically");
    }
    if (consentRequired(to.kind, to.remote, consent_) && !consentRecordedForNew)
        return Status::fail("offer.consent_missing", "the new provider needs your consent before it is contacted");
    return accept(to);
}

OfferSnapshot OnlineOfferPolicy::snapshot() const { return {mode_, choice_, target_}; }

Status OnlineOfferPolicy::withdraw(const OfferSnapshot& before) {
    // MG-828 (R6-252): only the journey's own pending acceptance can be taken back; a connection or a fallback has
    // its own outcome, and Offered/Offline have nothing to withdraw.
    if (mode_ != OfferMode::Accepted) return Status::fail("offer.not_accepted", "no pending AI acceptance to withdraw");
    if (inUse(before.mode) && !before.target)
        return Status::fail("offer.invalid_snapshot", "the recorded state names no provider for an accepted or connected session");
    mode_ = before.mode;
    choice_ = before.choice;
    target_ = before.target;
    return okStatus();  // no announcement: nothing moved to offline, the person only took back an acceptance
}

bool OnlineOfferPolicy::mayAutoResend(RequestOutcome o) { return o == RequestOutcome::NotSent; }

std::string OnlineOfferPolicy::stateLine() const {
    const ContactDecision d = target_ ? mayContact(*target_, false) : ContactDecision{false, mode_ == OfferMode::Offered ? "offer.not_accepted" : "offer.offline"};
    std::string line = "online-offer: mode=" + std::string(offerModeId(mode_)) + " contact=" + (d.allowed ? "allowed" : "refused") +
                       " reason=" + (d.code.empty() ? std::string("none") : d.code);
    return line;
}

}  // namespace mg::ai
