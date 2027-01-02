#pragma once
// MG-3655: the verb panel's transport over the Claude API route (mg::ai::apiroute::ApiVerbRoute), the "api" verb route
// beside the MG-3588 "cli" route. The panel shows the exact outbound text and asks the person to confirm before send();
// before the first send of a song this transport asks the person, on the GUI thread, to allow the Claude API for that song
// (naming the model, the account that pays and the cap; MG-4337: a yes counts for that account and key only). One attempt; nothing is resent; no other key, AI or offline path runs in
// its place. Tests pass a consent runner and a scripted mock provider; nothing reaches a real model or the network.
#include <QString>
#include <QWidget>

#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>

#include "ai_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"

namespace mg::gui {

class ApiRouteVerbTransport : public VerbTransport {
public:
    // Asks the person to allow the Claude API for this song; true = allowed. Called on the GUI thread. Empty: a modal
    // question box.
    using ConsentRunner = std::function<bool(const ai::apiroute::Preview& preview, const QString& songName)>;
    // The route session that is current now (GUI thread; null when none). MG-4106: when it is not this transport's
    // session, send() retires that session and refuses with route.api.retired before anything else, so a preview made
    // before a change of cap, price, model or connection never sends. Empty: no such check.
    using CurrentRoute = std::function<std::shared_ptr<ai::apiroute::ApiVerbRoute>()>;
    // MG-4866: true when a request was refused because the cost limit has no room for it, false when one was sent; called on the
    // sending thread with the session that was asked, which may have been replaced since.
    using LimitReached = std::function<void(const std::shared_ptr<ai::apiroute::ApiVerbRoute>& session, bool reached)>;
    // MG-2576: why the saved model may not be used now (it retired, also after the preview), else empty. Any thread; it reads the stored
    // settings itself. Asked first at every send, and again as the last step before the request leaves.
    using ModelHeld = std::function<std::optional<Error>()>;
    ApiRouteVerbTransport(std::shared_ptr<ai::apiroute::ApiVerbRoute> route, ConsentRunner runner = {}, CurrentRoute current = {},
                          LimitReached limitReached = {}, ModelHeld modelHeld = {});

    // MG-4833: shows why the cost record doesn't count and asks whether to start a new one; true = the person said yes. GUI thread.
    // Empty: a modal question box.
    using CostRecordRunner = std::function<bool(const QString& problem)>;
    void setCostRecordRunner(CostRecordRunner r) { costRecordRunner_ = std::move(r); }

    QString label() const override;
    bool isMock() const override;
    std::int64_t waitBeforeSendMs() const override;
    bool keptInSongRecord() const override;
    bool replaced() const override;
    VerbSendResult send(const ai::verbs::VerbRequest& prepared) override;
    void cancel() override;
    void recordOutcome(const ai::verbs::VerbOutcome& outcome) override;
    void answerKept(const std::string& callRecordId, const std::string& way) override;
    void setProject(const std::string& projectId, const QString& projectDir = {}) override;
    std::vector<ai::apiroute::UnusedAnswer> keptAnswers(const std::string& projectId) const override;  // MG-5231
    std::vector<ai::apiroute::UnusedAnswer> newSongAnswers() const override;  // MG-5284
    ai::apiroute::UnreadAnswers newSongAnswersUnread() const override;
    std::filesystem::path answersFolder() const override;
    ConsentMover consentMover() const override;
    void setSongTitle(const std::string& title) override;
    void setSongStored(bool stored) override;  // ruling 450

    std::string projectId() const;

private:
    bool askConsent(const ai::apiroute::Preview& preview);

    std::shared_ptr<ai::apiroute::ApiVerbRoute> route_;
    ConsentRunner runner_;
    CostRecordRunner costRecordRunner_;
    CurrentRoute current_;
    LimitReached limitReached_;
    ModelHeld modelHeld_;
    mutable std::mutex m_;
    std::string projectId_;
    std::map<std::string, std::string> sentFor_;  // MG-4803: call record id -> the key of the song it was sent for
    std::map<std::string, std::string> outcomeKey_;  // MG-5284 (M5): the same, kept after the kept line, for the outcome line
    std::string songTitle_;  // MG-4776
    bool songStored_ = true;  // ruling 450
};

// MG-5020: the song's name in the consent question: its title on one line, at most 120 characters (then "..."); without a
// title the internal id. The consent itself belongs to the id.
QString shownSongName(const std::string& title, const std::string& projectId);

// The default consent question (modal, GUI thread): model, account, cap and this request's worst case; true = allowed.
bool askApiConsentBox(const ai::apiroute::Preview& preview, const QString& songName);

// MG-4716: the reopen notice of open Claude API calls: one modal box with one button, OK. `text` is
// ai::apiroute::reopenNoticeText (its first line the title, the rest the body); nothing is shown for an empty text. A sink, when
// set, receives title and body in place of the box (tests).
using OpenCallsNoticeSink = std::function<void(const QString& title, const QString& body)>;
void setOpenCallsNoticeSink(OpenCallsNoticeSink sink);
void showOpenCallsNotice(QWidget* parent, const std::string& text);

// The "api" verb route: chosen() says the person chose the Claude API; route() returns the current route session
// (cached state only, null when not built or not available); probe() builds it on the person's click.
void installApiVerbTransport(std::function<bool()> chosen, std::function<std::shared_ptr<ai::apiroute::ApiVerbRoute>()> route,
                             std::function<void()> probe, ApiRouteVerbTransport::ConsentRunner runner = {},
                             ApiRouteVerbTransport::LimitReached limitReached = {}, ApiRouteVerbTransport::ModelHeld modelHeld = {},
                             std::function<std::string()> unavailable = {});

}  // namespace mg::gui
