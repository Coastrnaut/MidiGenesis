// Qt-free online-offer default policy check (MG-585): links only mg_core; runs in every preset including core-only.
// Acceptance: zero contact before acceptance; the offline fallback always announced; no silent provider switch; no
// automatic resend of uncertain requests; the stored choice reads back fail closed.
// - defaults: no stored choice -> Offered, AI recommended, every provider refused (offer.not_accepted);
// - decision table: mode x kind x remote x loopback policy x consent against an oracle written here from the spec
//   (independent of the implementation);
// - fallback: every reason from Accepted/Connected gives exactly one announcement with message and retry hint; repeated
//   identical reasons add none; choose offline and a stored offline choice announce; no secrets or prompt text;
// - switches: an automatic switch (remote->remote, remote->loopback, loopback->remote) is always refused and announced;
//   a person's switch needs the new provider's consent;
// - resend: only NotSent; - choice text round trip and damaged values;
// - 2,000 random operation sequences against a reference state machine (invariants of data-model.md).
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/online_offer.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ai;

namespace {
const ProviderTarget kClaude{"claude@api.anthropic.com", ProviderKind::Claude, true};
const ProviderTarget kRemoteCompat{"compatible@llm.example.org", ProviderKind::LocalCompatible, true};
const ProviderTarget kLoopback{"lmstudio@127.0.0.1:1234", ProviderKind::LocalCompatible, false};
const ProviderTarget kMock{"mock", ProviderKind::Mock, false};
const ProviderTarget kOfflineKind{"offline", ProviderKind::Offline, false};
const char* kPromptFixture = "a sad waltz about my neighbour's cat";

bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }
bool clean(const FallbackAnnouncement& a) {
    for (const std::string* s : {&a.message, &a.retryHint, &a.provider, &a.reasonId})
        if (has(*s, "sk-ant-") || has(*s, "@example") || has(*s, kPromptFixture)) return false;
    // A provider display name may contain '@' (claude@host); messages and hints never contain an e-mail-like token.
    return !has(a.message, "@") && !has(a.retryHint, "@");
}

// ---- reference model (from the spec and data-model.md, written independently of src/ai/provider/online_offer.cpp) ----
struct Model {
    OfferMode mode = OfferMode::Offered;
    std::optional<ProviderTarget> target;
    std::optional<FallbackReason> lastFallback;
    std::size_t announcements = 0;
    ConsentPolicy consent;
    std::optional<ProviderTarget> shown;  // MG-1291: the recipient the person was shown last (none before the first connect)
};
bool sameT(const ProviderTarget& a, const ProviderTarget& b) { return a.name == b.name && a.kind == b.kind && a.remote == b.remote; }
std::string oracleCode(const Model& m, const ProviderTarget& p, bool consentRecorded) {
    if (m.mode == OfferMode::Offline || m.mode == OfferMode::Fallback) return "offer.offline";
    if (m.mode == OfferMode::Offered) return "offer.not_accepted";
    if (!m.target || !sameT(*m.target, p)) return "offer.provider_mismatch";
    if (consentRequired(p.kind, p.remote, m.consent) && !consentRecorded) return "offer.consent_missing";
    if (m.shown && !sameT(*m.shown, p)) return "offer.disclosure_pending";
    return "";
}

int defaults() {
    OnlineOfferPolicy p;
    CHECK(p.mode() == OfferMode::Offered);
    CHECK(p.choice() == OfferChoice::Undecided);
    CHECK(p.aiRecommended());
    CHECK(!p.target());
    CHECK(p.announcements().empty());
    for (const auto& t : {kClaude, kRemoteCompat, kLoopback, kMock})
        for (bool consent : {false, true}) {
            const auto d = p.mayContact(t, consent);
            CHECK(!d.allowed && d.code == "offer.not_accepted");
        }
    CHECK(offerModeId(p.mode()) == "offered");
    CHECK(has(p.stateLine(), "mode=offered") && has(p.stateLine(), "contact=refused") && has(p.stateLine(), "offer.not_accepted"));
    // A stored "ai" choice preselects AI but never allows contact by itself (reopening cannot trigger requests).
    OnlineOfferPolicy again(OfferChoice::Ai);
    CHECK(again.mode() == OfferMode::Offered && again.aiRecommended() && again.choice() == OfferChoice::Ai);
    CHECK(!again.mayContact(kClaude, true).allowed);
    CHECK(has(again.stateLine(), "contact=refused"));
    // A stored offline choice starts offline, announced.
    OnlineOfferPolicy off(OfferChoice::Offline);
    CHECK(off.mode() == OfferMode::Offline && !off.aiRecommended());
    CHECK(off.announcements().size() == 1 && off.announcements()[0].reasonId == "stored_offline");
    CHECK(off.mayContact(kLoopback, true).code == "offer.offline");
    return 0;
}

int acceptAndContact() {
    OnlineOfferPolicy p;
    const auto bad = p.accept(kOfflineKind);
    CHECK(!bad.ok() && bad.error().code == "offer.not_a_provider");
    CHECK(p.mode() == OfferMode::Offered);
    CHECK(p.accept(kClaude).ok());
    CHECK(p.mode() == OfferMode::Accepted && p.choice() == OfferChoice::Ai);
    CHECK(p.mayContact(kClaude, false).code == "offer.consent_missing");  // remote Claude needs recorded consent
    CHECK(p.mayContact(kClaude, true).allowed);
    CHECK(p.mayContact(kRemoteCompat, true).code == "offer.provider_mismatch");
    CHECK(p.connected().ok() && p.mode() == OfferMode::Connected);
    CHECK(p.mayContact(kClaude, true).allowed);
    OnlineOfferPolicy q;
    CHECK(!q.connected().ok() && q.connected().error().code == "offer.not_accepted");
    // Loopback: exempt by default (MG-171), consent under "require" (MG-486).
    OnlineOfferPolicy lb;
    CHECK(lb.accept(kLoopback).ok());
    CHECK(lb.mayContact(kLoopback, false).allowed);
    OnlineOfferPolicy lbr(OfferChoice::Undecided, ConsentPolicy{LoopbackConsent::Require});
    CHECK(lbr.accept(kLoopback).ok());
    CHECK(lbr.mayContact(kLoopback, false).code == "offer.consent_missing");
    CHECK(lbr.mayContact(kLoopback, true).allowed);
    return 0;
}

int decisionTable() {
    const std::vector<ProviderTarget> targets{kClaude, kRemoteCompat, kLoopback, kMock};
    int rows = 0;
    for (auto lb : {LoopbackConsent::Exempt, LoopbackConsent::Require})
        for (int stage = 0; stage < 5; ++stage)  // 0 offered, 1 accepted, 2 connected, 3 fallback, 4 offline
            for (const auto& accepted : targets)
                for (const auto& asked : targets)
                    for (bool consent : {false, true}) {
                        OnlineOfferPolicy p(OfferChoice::Undecided, ConsentPolicy{lb});
                        Model m;
                        m.consent = ConsentPolicy{lb};
                        if (stage >= 1 && stage <= 3) {
                            CHECK(p.accept(accepted).ok());
                            m.mode = OfferMode::Accepted;
                            m.target = accepted;
                        }
                        if (stage == 2) { CHECK(p.connected().ok()); m.mode = OfferMode::Connected; }
                        if (stage == 3) { CHECK(p.fallback(FallbackReason::ConnectionFailed)); m.mode = OfferMode::Fallback; }
                        if (stage == 4) { CHECK(p.chooseOffline()); m.mode = OfferMode::Offline; }
                        const auto d = p.mayContact(asked, consent);
                        const std::string want = oracleCode(m, asked, consent);
                        if (d.code != want || d.allowed != want.empty()) {
                            std::fprintf(stderr, "table: stage %d accepted %s asked %s consent %d -> %s, want %s\n", stage,
                                         accepted.name.c_str(), asked.name.c_str(), int(consent), d.code.c_str(), want.c_str());
                            return 1;
                        }
                        ++rows;
                    }
    CHECK(rows == 2 * 5 * 4 * 4 * 2);
    return 0;
}

int fallbackAnnounced() {
    for (FallbackReason r : kAllFallbackReasons) {
        if (r == FallbackReason::Declined || r == FallbackReason::StoredOffline) continue;  // person/start reasons
        for (bool connectedFirst : {false, true}) {
            OnlineOfferPolicy p;
            CHECK(p.accept(kClaude).ok());
            if (connectedFirst) CHECK(p.connected().ok());
            const auto a = p.fallback(r);
            CHECK(a.has_value());
            CHECK(p.mode() == OfferMode::Fallback);
            CHECK(a->reason == r && a->reasonId == fallbackReasonId(r) && !a->reasonId.empty());
            CHECK(!a->message.empty() && !a->retryHint.empty());
            CHECK(has(a->message, "offline"));
            CHECK(a->provider == kClaude.name);
            CHECK(clean(*a));
            CHECK(p.announcements().size() == 1);
            CHECK(!p.fallback(r).has_value());  // repeated identical reason: no new announcement
            CHECK(p.announcements().size() == 1);
            const FallbackReason other = r == FallbackReason::ConnectionFailed ? FallbackReason::ProviderRefused : FallbackReason::ConnectionFailed;
            CHECK(p.fallback(other).has_value());  // a new reason is announced
            CHECK(p.announcements().size() == 2);
            CHECK(!p.mayContact(kClaude, true).allowed);
        }
    }
    // AI asked for from the offer but unusable (e.g. nothing set up): announced too.
    OnlineOfferPolicy idle;
    const auto nc = idle.fallback(FallbackReason::NotConfigured);
    CHECK(nc && nc->reasonId == "not_configured" && nc->provider.empty() && idle.mode() == OfferMode::Fallback);
    // Already offline by choice: a failure report changes nothing and announces nothing.
    OnlineOfferPolicy chosen(OfferChoice::Offline);
    CHECK(!chosen.fallback(FallbackReason::ConnectionFailed).has_value() && chosen.mode() == OfferMode::Offline);
    CHECK(chosen.announcements().size() == 1);
    // Choosing offline is announced once.
    OnlineOfferPolicy p;
    const auto d = p.chooseOffline();
    CHECK(d && d->reasonId == "declined" && has(d->message, "offline") && !d->retryHint.empty() && clean(*d));
    CHECK(p.mode() == OfferMode::Offline && p.choice() == OfferChoice::Offline && !p.aiRecommended());
    CHECK(!p.chooseOffline().has_value() && p.announcements().size() == 1);
    // Accept again after offline: contact possible again after consent.
    CHECK(p.accept(kClaude).ok() && p.mayContact(kClaude, true).allowed);
    // Ids are distinct.
    std::vector<std::string> ids;
    for (FallbackReason r : kAllFallbackReasons) {
        const std::string id(fallbackReasonId(r));
        for (const auto& seen : ids) CHECK(seen != id);
        ids.push_back(id);
    }
    return 0;
}

int switches() {
    struct Case { ProviderTarget from, to; };
    const std::vector<Case> cases{{kClaude, kRemoteCompat}, {kRemoteCompat, kClaude}, {kClaude, kLoopback}, {kLoopback, kClaude}};
    for (const auto& c : cases)
        for (bool consent : {false, true}) {
            OnlineOfferPolicy p;
            CHECK(p.accept(c.from).ok());
            CHECK(p.connected().ok());
            const auto s = p.requestSwitch(c.to, SwitchOrigin::Automatic, consent);
            CHECK(!s.ok() && s.error().code == "offer.switch_refused");
            CHECK(p.target() && sameT(*p.target(), c.from));  // target never changes automatically
            CHECK(p.mode() == OfferMode::Fallback);
            CHECK(!p.announcements().empty() && p.announcements().back().reasonId == "switch_refused");
            CHECK(!p.mayContact(c.to, true).allowed && !p.mayContact(c.from, true).allowed);
        }
    // A person's switch: refused without the new provider's required consent, allowed with it.
    OnlineOfferPolicy p;
    CHECK(p.accept(kLoopback).ok());
    const auto noConsent = p.requestSwitch(kClaude, SwitchOrigin::PersonChoice, false);
    CHECK(!noConsent.ok() && noConsent.error().code == "offer.consent_missing");
    CHECK(sameT(*p.target(), kLoopback));
    CHECK(p.requestSwitch(kClaude, SwitchOrigin::PersonChoice, true).ok());
    CHECK(sameT(*p.target(), kClaude) && p.mode() == OfferMode::Accepted);
    CHECK(p.mayContact(kClaude, true).allowed);
    // Loopback under the exempt policy needs no consent for a person's switch.
    CHECK(p.requestSwitch(kLoopback, SwitchOrigin::PersonChoice, false).ok());
    // Automatic switch while nothing was accepted: refused, nothing to fall back from.
    OnlineOfferPolicy idle;
    CHECK(!idle.requestSwitch(kClaude, SwitchOrigin::Automatic, true).ok() && idle.mode() == OfferMode::Offered && !idle.target());
    return 0;
}

int resend() {
    CHECK(OnlineOfferPolicy::mayAutoResend(RequestOutcome::NotSent));
    CHECK(!OnlineOfferPolicy::mayAutoResend(RequestOutcome::Uncertain));
    CHECK(!OnlineOfferPolicy::mayAutoResend(RequestOutcome::Failed));
    CHECK(!OnlineOfferPolicy::mayAutoResend(RequestOutcome::Succeeded));
    return 0;
}

int choiceText() {
    for (OfferChoice c : {OfferChoice::Undecided, OfferChoice::Ai, OfferChoice::Offline}) CHECK(parseOfferChoice(offerChoiceText(c)) == c);
    CHECK(offerChoiceText(OfferChoice::Undecided) == "undecided");
    CHECK(offerChoiceText(OfferChoice::Ai) == "ai");
    CHECK(offerChoiceText(OfferChoice::Offline) == "offline");
    const std::string junk(1024, 'x');
    for (std::string_view v : {std::string_view("AI"), std::string_view(" ai"), std::string_view("ai "), std::string_view("online"),
                               std::string_view(""), std::string_view("Offline"), std::string_view("true"), std::string_view(junk)})
        CHECK(parseOfferChoice(v) == OfferChoice::Undecided);
    static_assert(kOfferChoiceSettingKey == "ai/onlineOffer/choice");
    return 0;
}

// ---- random sequences against the reference model ----
struct Rng {
    std::uint64_t s;
    std::uint32_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return std::uint32_t(s >> 33); }
};

int randomSequences() {
    const std::vector<ProviderTarget> targets{kClaude, kRemoteCompat, kLoopback, kMock};
    Rng rng{2026};
    for (int seq = 0; seq < 2000; ++seq) {
        const OfferChoice start = static_cast<OfferChoice>(rng.next() % 3);
        const ConsentPolicy cp{rng.next() % 2 ? LoopbackConsent::Exempt : LoopbackConsent::Require};
        OnlineOfferPolicy p(start, cp);
        Model m;
        m.consent = cp;
        if (start == OfferChoice::Offline) { m.mode = OfferMode::Offline; m.announcements = 1; }
        for (int step = 0; step < 25; ++step) {
            const auto& t = targets[rng.next() % targets.size()];
            const bool consent = rng.next() % 2;
            switch (rng.next() % 6) {
                case 0:
                    CHECK(p.accept(t).ok());
                    m.mode = OfferMode::Accepted; m.target = t; m.lastFallback.reset();
                    break;
                case 1: {
                    const bool wasOffline = m.mode == OfferMode::Offline;
                    const auto a = p.chooseOffline();
                    CHECK(a.has_value() == !wasOffline);
                    if (!wasOffline) { m.mode = OfferMode::Offline; ++m.announcements; m.lastFallback.reset(); }
                    break;
                }
                case 2: {
                    const bool inUse = m.mode == OfferMode::Accepted || m.mode == OfferMode::Connected;
                    CHECK(p.connected().ok() == inUse);
                    if (inUse) {
                        m.mode = OfferMode::Connected;
                        if (!m.shown) m.shown = m.target;
                    }
                    break;
                }
                case 3: {
                    const FallbackReason r = kAllFallbackReasons[2 + rng.next() % 5];
                    const bool inUse = m.mode == OfferMode::Accepted || m.mode == OfferMode::Connected || m.mode == OfferMode::Offered;
                    const bool newReason = m.mode == OfferMode::Fallback && m.lastFallback != r;
                    const auto a = p.fallback(r);
                    CHECK(a.has_value() == (inUse || newReason));
                    if (inUse || newReason) { m.mode = OfferMode::Fallback; m.lastFallback = r; ++m.announcements; }
                    break;
                }
                case 4: {
                    const bool inUse = m.mode == OfferMode::Accepted || m.mode == OfferMode::Connected;
                    CHECK(!p.requestSwitch(t, SwitchOrigin::Automatic, consent).ok());
                    // Only a provider in use falls back; refusing an automatic switch from Offered/Offline/Fallback
                    // changes nothing.
                    if (inUse) { m.mode = OfferMode::Fallback; m.lastFallback = FallbackReason::SwitchRefused; ++m.announcements; }
                    break;
                }
                default: {
                    const bool need = consentRequired(t.kind, t.remote, cp);
                    const auto s = p.requestSwitch(t, SwitchOrigin::PersonChoice, consent);
                    CHECK(s.ok() == (!need || consent));
                    if (s.ok()) { m.mode = OfferMode::Accepted; m.target = t; m.lastFallback.reset(); }
                    break;
                }
            }
            // Invariants.
            CHECK(p.mode() == m.mode);
            CHECK(p.announcements().size() == m.announcements);
            if (m.mode == OfferMode::Offline || m.mode == OfferMode::Fallback) CHECK(!p.announcements().empty());
            if (m.target) CHECK(p.target() && sameT(*p.target(), *m.target));
            for (const auto& a : p.announcements()) CHECK(clean(a) && !a.message.empty() && !a.retryHint.empty());
            for (const auto& q : targets)
                for (bool c : {false, true}) {
                    const auto d = p.mayContact(q, c);
                    const std::string want = oracleCode(m, q, c);
                    CHECK(d.code == want && d.allowed == want.empty());
                }
        }
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(online_offer_check) {
    struct Part { const char* name; int (*fn)(); };
    const Part parts[] = {{"defaults", defaults}, {"accept", acceptAndContact}, {"table", decisionTable}, {"fallback", fallbackAnnounced},
                          {"switches", switches}, {"resend", resend},          {"choice", choiceText},   {"random", randomSequences}};
    int failed = 0;
    for (const auto& p : parts) {
        const int rc = p.fn();
        std::printf("[%s] %s\n", rc ? "FAIL" : "ok", p.name);
        failed += rc;
    }
    if (failed) {
        std::printf("online_offer_check: FAILED (%d parts)\n", failed);
        return 1;
    }
    std::printf("online_offer_check: OK (8 parts, 320-row decision table, 2000 random sequences)\n");
    return 0;
}
