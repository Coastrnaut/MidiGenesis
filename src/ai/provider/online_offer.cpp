// MG-585 online-offer default policy (owner amendment 2026-12-01). See include/midigenesis/ai/online_offer.h.
#include "midigenesis/ai/online_offer.h"

#include "midigenesis/ai/privacy.h"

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

bool sameRecipient(const ProviderTarget& a, const ProviderTarget& b) {
    return sameTarget(a, b) && a.destination == b.destination && a.model == b.model;
}

SendDisclosure sendDisclosureFor(const ProviderTarget& to, std::string_view feature) {
    const RetentionDisclosure known = retentionDisclosure(to.kind, to.remote);
    SendDisclosure d{to.name, to.destination, to.model, std::string(feature), known.summary, {}};
    for (const auto& fact : known.facts) d.retention += " " + fact;
    d.retention += " " + known.controlledBy;
    if (!known.leavesComputer) d.uncertainty = "Nothing leaves this computer.";
    else if (known.sourceUrl.empty()) d.uncertainty = "How long this recipient keeps the request is not known to MidiGenesis.";
    else
        d.uncertainty = "As the provider's documentation stated on " + known.checkedOn + " (" + known.sourceUrl + "); not confirmed for " +
                        (to.model.empty() ? std::string("this model") : to.model) + ".";
    return d;
}

std::vector<std::string> sendDisclosureLines(const SendDisclosure& d) {
    return {"Used for: " + d.feature, "What the recipient keeps: " + d.retention, "How sure this is: " + d.uncertainty};
}

StructuredResponse OneRequestProvider::send(const StructuredRequest& req) {
    if (req.maxTokens > maxOutputTokens_)
        return failedResponse(*this, makeFailure(FailureKind::PolicyRefused, "offer.limit_exceeded",
                                                 "this request may answer with more than the offer showed; nothing was sent"));
    if (used_.exchange(true))
        return failedResponse(*this, makeFailure(FailureKind::PolicyRefused, "offer.decision_needed",
                                                 "you allowed one request to this AI and it was used; nothing more was sent"));
    if (!keyCheck_) return inner_->send(req);
    StructuredRequest asked = req;  // its sender compared the account of the person's own AI, which has none
    asked.keyCheck = keyCheck_;
    return inner_->send(asked);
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
    offer_.reset();  // MG-1291: an accepted provider ends an open cloud offer and a one-request permission
    once_.reset();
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
    if (!shown_) shown_ = target_;  // MG-1291: the first recipient was presented by the connection itself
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
    if (shown_ && !sameRecipient(*shown_, p)) return {false, "offer.disclosure_pending"};
    if (once_ && onceUsed_) return {false, "offer.decision_needed"};
    return {true, ""};
}

Status OnlineOfferPolicy::acknowledgeDisclosure(const SendDisclosure& d) {
    if (!target_ || !shown_ || sameRecipient(*shown_, *target_))
        return Status::fail("offer.no_disclosure_pending", "there is no new recipient to confirm");
    if (d.provider != target_->name || d.destination != target_->destination || d.model != target_->model)
        return Status::fail("offer.disclosure_stale", "this describes another recipient than the one that would get the request; nothing was sent");
    shown_ = target_;
    return okStatus();
}

Status OnlineOfferPolicy::sendStarted(const ProviderTarget& p, std::string_view feature, int maxOutputTokens) {
    if (shown_ && !sameRecipient(*shown_, p))
        return Status::fail("offer.disclosure_pending", "the new recipient was not shown to you yet; nothing was sent");
    if (once_) {
        if (onceUsed_) return Status::fail("offer.decision_needed", "you allowed one request to this AI and it was used; nothing more was sent");
        if (feature != once_->disclosure.feature)
            return Status::fail("offer.feature_mismatch", "you allowed one request for something else; nothing was sent");
        if (maxOutputTokens > once_->maxOutputTokens)
            return Status::fail("offer.limit_exceeded", "this request may answer with more than the offer showed; nothing was sent");
        onceUsed_ = true;
    }
    if (!shown_) shown_ = p;
    return okStatus();
}

std::optional<CloudOffer> OnlineOfferPolicy::offerCloud(const ProviderTarget& cloud, std::string_view feature, int maxOutputTokens) {
    const bool localFailed = mode_ == OfferMode::Fallback && !announcements_.empty() && announcements_.back().reason == FallbackReason::ConnectionFailed &&
                             target_ && target_->kind == ProviderKind::LocalCompatible && !target_->remote;
    if (!localFailed || !cloud.remote || declinedAt_ == announcements_.size()) return std::nullopt;
    offer_ = CloudOffer{cloud, sendDisclosureFor(cloud, feature), maxOutputTokens};
    return offer_;
}

Status OnlineOfferPolicy::answerCloudOffer(bool accept, bool consentRecorded) {
    if (!offer_) return Status::fail("offer.no_offer", "no other AI was offered");
    if (!accept) {
        declinedAt_ = announcements_.size();
        offer_.reset();
        return okStatus();
    }
    const CloudOffer taken = *offer_;
    if (auto s = requestSwitch(taken.cloud, SwitchOrigin::PersonChoice, consentRecorded); !s.ok()) return s;
    shown_ = taken.cloud;  // the offer showed this recipient
    once_ = taken;
    onceUsed_ = false;
    return okStatus();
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
    offer_.reset();
    once_.reset();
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
