#pragma once
// MG-3589 seam between the verb panel and the backend that sends a prepared verb request. The panel shows the exact
// outbound text and asks the person to confirm before it calls send(); a transport sends once, never resends, never falls
// back to another backend, and reports a cancelled call as cancelled. The MG-3588 studio CLI route (CliStudioRoute:
// prepare, its own preview and consent, guard, send, call record) joins here with one adapter at merge; until then
// ModelProviderVerbTransport adapts any ai::ModelProvider (tests: the scripted mock, never a real model).
#include <QString>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/api_verb_route.h"  // MG-5231: UnusedAnswer
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/verbs.h"

class QWidget;

namespace mg::gui {

struct VerbSendResult {
    bool ok = false;           // a reply arrived
    bool cancelled = false;    // the person cancelled (nothing applied, nothing resent)
    bool requestLeft = false;  // MG-4784: with cancelled: the request had gone out, so it may still be charged
    std::string reply;         // the reply text (ok); also the text that arrived with a failed call
    std::string replyFile;     // MG-3939: the file (UTF-8 path) to which the backend saved the reply, "" when there is none
    bool replyFileComplete = false;  // that file equals `reply` byte for byte
    bool replyStoreFailed = false;   // MG-5231: the backend tried to store `reply` and couldn't (only in the window)
    bool unusedReply = false;  // MG-4046: cancelled, but `reply` had arrived whole; replyFile is "" when it could not be saved
    std::string failureCode;   // !ok: the backend's refusal or failure code
    std::string failureText;
    std::string callRecordId;  // the backend's call record id (MG-3588 route: the call record), "" when none started
    // MG-1329 FR-012: a kept answer of another model than `modelAsked`; "" = the answer named no model. Shown and recorded.
    std::optional<std::string> modelServed;
    std::string modelAsked;    // set with modelServed
    std::string callNote;      // MG-4865: cancelled: whether a request had gone out, and what it counts as ("" = not known)
    std::string cliVersion;    // recorded in the candidate details when known
    std::string repeatsNote;   // MG-4369: plain words when Claude Code repeated the request in spite of the 0, else ""; MG-4774: also when the call's record could not be saved
    // MG-4260: `reply` may also hold what came with a failure or before a cancel (shown, never applied).
    std::optional<std::int64_t> recordedExchange;  // MG-4207: the row of this call in the song's record
    std::string stopReasonRaw;  // "" when Claude Code reported none (MG-4619)
    bool stopReasonInferred = false;  // MG-4619: an ok reply that came with no stop reason
};

// MG-4440: how the consent for the song `from` (of the New song window) becomes that of the song `to`, which was stored from it. `place`:
// where the consents are; one move for each place is enough.
struct ConsentMover {
    std::string place;
    std::function<Status(const std::string& from, const std::string& to)> move;
};

class VerbTransport {
public:
    virtual ~VerbTransport() = default;
    // The announced backend, shown beside the sentence (FR-001), e.g. "Claude Code (subscription) 2.1.0".
    virtual QString label() const = 0;
    virtual bool isMock() const = 0;
    // MG-4207, MG-4260: the studio's connection keeps each call in the record of the open song.
    virtual bool keptInSongRecord() const { return false; }
    // MG-4260 FR-032: the AI settings or the open song changed after this transport was made; a running send
    // goes on (false when it is being stopped), the next is refused.
    virtual bool replaced() const { return false; }
    // MG-4822: how long the running send is still held back here after a rate limit, in milliseconds; above 0 nothing of it has left.
    virtual std::int64_t waitBeforeSendMs() const { return 0; }
    // Blocking; called off the GUI thread. One attempt.
    virtual VerbSendResult send(const ai::verbs::VerbRequest& request) = 0;
    virtual void cancel() = 0;  // from the GUI thread while send() runs
    // FR-014: the outcome of the verb with the call record id (the route writes it beside its call record).
    virtual void recordOutcome(const ai::verbs::VerbOutcome& outcome) { (void)outcome; }
    // MG-4803: the answer of this call was kept, or the person let it go (`way`: ai::apiroute's in_song, file, dropped).
    // Goes to the transport that sent the call, also when another one is in use now.
    virtual void answerKept(const std::string& callRecordId, const std::string& way) { (void)callRecordId, (void)way; }
    // The song the next send is for (the panel names it before each send; the MG-3588 route keeps consent and records
    // per project). projectDir empty: the transport's own default folder for that project.
    virtual void setProject(const std::string& projectId, const QString& projectDir) {
        (void)projectId;
        (void)projectDir;
    }
    // MG-4776: the title of that song, for messages about its records.
    virtual void setSongTitle(const std::string& title) { (void)title; }
    // Ruling 450: false while the song has no stored folder (the new-song window); set with setProject before each send.
    virtual void setSongStored(bool stored) { (void)stored; }
    // MG-4936: the window that asks for the next send (from the GUI thread). A route that opens a window of its own makes it
    // the parent, so that closing the studio finds a running send whichever window is active.
    virtual void setAskingWindow(QWidget* window) { (void)window; }
    // MG-5231: the stored answers of this song's earlier requests that weren't used, newest first; reads only. Only the Claude
    // API route keeps them.
    virtual std::vector<ai::apiroute::UnusedAnswer> keptAnswers(const std::string& projectId) const {
        (void)projectId;
        return {};
    }
    // MG-5284 (FR-009): the answers of new songs that were never stored, newest first, and those left out because their record is
    // missing or damaged (counted only); the folder that holds the records (empty: this transport keeps none). Read only.
    virtual std::vector<ai::apiroute::UnusedAnswer> newSongAnswers() const { return {}; }
    virtual ai::apiroute::UnreadAnswers newSongAnswersUnread() const { return {}; }
    virtual std::filesystem::path answersFolder() const { return {}; }
    // MG-4440: usable also after this transport is gone. Without `move`: this transport keeps no consent per song.
    virtual ConsentMover consentMover() const { return {}; }
};

// Any ai::ModelProvider as a transport: the request text is the one user turn; the response's request id is the call
// record id.
class ModelProviderVerbTransport : public VerbTransport {
public:
    ModelProviderVerbTransport(std::shared_ptr<ai::ModelProvider> provider, QString label, int maxTokens = 8192)
        : provider_(std::move(provider)), label_(std::move(label)), maxTokens_(maxTokens) {}
    QString label() const override { return label_; }
    bool isMock() const override { return provider_->isMock(); }
    std::int64_t waitBeforeSendMs() const override { return provider_->waitBeforeSendMs(); }
    VerbSendResult send(const ai::verbs::VerbRequest& request) override {
        if (const auto no = ai::privateRefusal(request.content)) {  // MG-4338
            VerbSendResult refused;
            refused.failureCode = no->code;
            refused.failureText = no->message;
            return refused;
        }
        if (auto rights = ai::sendrights::checkSend(request.material, request.rights, request.textSha256); !rights.ok()) {
            VerbSendResult refused;  // MG-3449: imported material without the person's confirmation: no provider call
            refused.failureCode = rights.error().code;
            refused.failureText = rights.error().message;
            return refused;
        }
        cancelled_ = false;
        provider_->resetCancel();
        ai::StructuredRequest req;
        req.maxTokens = maxTokens_;
        req.role = "ai_verb";
        req.content = request.content;
        req.turns.push_back(ai::ChatTurn{"user", request.text, {}, {}, {}});
        req.lastCheck = request.lastCheck;
        const auto no = ai::refusedAtLast(req);  // MG-4740: a layer inside that waits asks again
        const auto r = no ? ai::failedResponse(*provider_, *no) : provider_->send(req);
        VerbSendResult out;
        out.callRecordId = r.requestId;
        if (cancelled_) {
            out.cancelled = true;
            out.requestLeft = r.ok || r.usage.reported || !ai::failedBeforeSending(r.failure);
            return out;
        }
        out.ok = r.ok;
        out.reply = r.text;
        if (!r.ok) {
            out.failureCode = r.failure.code.empty() ? std::string("ai.provider.failed") : r.failure.code;
            out.failureText = r.failure.message;
        }
        return out;
    }
    void cancel() override {
        cancelled_ = true;
        provider_->cancel();
    }
    std::vector<ai::verbs::VerbOutcome> outcomes;  // recorded outcomes (tests read them)
    void recordOutcome(const ai::verbs::VerbOutcome& o) override { outcomes.push_back(o); }

private:
    std::shared_ptr<ai::ModelProvider> provider_;
    QString label_;
    int maxTokens_;
    std::atomic<bool> cancelled_{false};
};

// The studio's verb backend. Join point for the MG-3588 route: the AI settings wiring calls setVerbTransportSource with an
// adapter over CliStudioRoute when the person chooses Claude Code (and clears it when they leave it). Until a source is
// set, the panel says no AI is connected and sends nothing; there is no default backend and no fallback.
using VerbTransportSource = std::function<std::shared_ptr<VerbTransport>()>;
inline VerbTransportSource& verbTransportSourceSlot() {
    static VerbTransportSource source;
    return source;
}
inline void setVerbTransportSource(VerbTransportSource source) { verbTransportSourceSlot() = std::move(source); }
// MG-3655: named verb routes beside the test override above. "cli" (MG-3588, Claude Code) comes before "api" (the
// Claude API): the first chosen route decides, and when it is chosen but not available there is no transport, so a chosen
// Claude Code that is missing never falls to the API (no silent switch).
struct VerbRoute {
    std::function<bool()> chosen;                                // the person chose this backend for the verbs
    std::function<std::shared_ptr<VerbTransport>()> transport;  // cached state only; null when not available
    std::function<void()> probe;                                 // run only on the person's click; may be empty
    std::function<std::string()> unavailable;                    // MG-4650 (finding 13): why there is no transport now; may be empty
};
inline std::vector<std::pair<std::string, VerbRoute>>& verbRoutesSlot() {
    static std::vector<std::pair<std::string, VerbRoute>> routes;
    return routes;
}
inline int verbRouteRank(const std::string& name) { return name == "cli" ? 0 : name == "api" ? 1 : 2; }
inline void setVerbRoute(const std::string& name, VerbRoute route) {
    auto& rs = verbRoutesSlot();
    for (auto& [n, r] : rs)
        if (n == name) {
            r = std::move(route);
            return;
        }
    rs.emplace_back(name, std::move(route));
    std::stable_sort(rs.begin(), rs.end(), [](const auto& a, const auto& b) { return verbRouteRank(a.first) < verbRouteRank(b.first); });
}
inline void clearVerbRoute(const std::string& name) {
    auto& rs = verbRoutesSlot();
    rs.erase(std::remove_if(rs.begin(), rs.end(), [&](const auto& e) { return e.first == name; }), rs.end());
}
// The name of the first chosen route ("cli", "api"), or "" when none is chosen.
inline std::string chosenVerbRoute() {
    for (const auto& [n, r] : verbRoutesSlot())
        if (r.chosen && r.chosen()) return n;
    return {};
}
// MG-4650 (finding 13): the reason the chosen route keeps for having no transport now, or "" (then the panel's own words stand).
inline std::string chosenVerbUnavailable() {
    for (const auto& [n, r] : verbRoutesSlot())
        if (r.chosen && r.chosen()) return r.unavailable ? r.unavailable() : std::string();
    return {};
}
inline std::shared_ptr<VerbTransport> currentVerbTransport() {
    if (const auto& s = verbTransportSourceSlot()) return s();
    for (const auto& [n, r] : verbRoutesSlot())
        if (r.chosen && r.chosen()) return r.transport ? r.transport() : nullptr;
    return nullptr;
}
// MG-3588 (reader L6): looking for the backend's program (a CLI probe) happens only on an explicit action of the person
// (Prepare send, Create); currentVerbTransport() and the panel's header use the cached state only. Empty: no probe.
inline std::function<void()>& verbTransportProbeSlot() {
    static std::function<void()> probe;
    return probe;
}
inline void setVerbTransportProbe(std::function<void()> probe) { verbTransportProbeSlot() = std::move(probe); }
inline void probeVerbTransport() {
    if (const auto& p = verbTransportProbeSlot()) p();
    for (const auto& [n, r] : verbRoutesSlot())
        if (r.chosen && r.chosen()) {
            if (r.probe) r.probe();
            break;
        }
}
// Whether the person chose an AI verb backend (Claude Code), connected or not. Create uses it to refuse, with a named
// reason, instead of making an offline song when the chosen backend is missing or not connected (no silent fallback).
inline std::function<bool()>& verbBackendChosenSlot() {
    static std::function<bool()> chosen;
    return chosen;
}
inline void setVerbBackendChosen(std::function<bool()> chosen) { verbBackendChosenSlot() = std::move(chosen); }
inline bool verbBackendChosen() {
    const auto& c = verbBackendChosenSlot();
    return (c && c()) || !chosenVerbRoute().empty();
}

}  // namespace mg::gui
