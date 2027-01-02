#pragma once
// MG-3589 T016 / MG-3588 join: the verb panel's transport over the studio's Claude Code route (CliStudioRoute). Every
// verb send goes through the route's own send preview (CliSendPreviewDialog: exact outbound text, usage readings, calls
// left, consent before the first call of the project, the guard at Send and again right before the program starts), so
// nothing reaches the CLI without that preview. One attempt; nothing is resent; no other AI runs in its place. The call
// record id is the route's call number; recordOutcome appends the verb's outcome to the project's provider folder
// (outcomes.jsonl beside calls.jsonl, the --outcomes input of `studio proof-d record`).
#include <QPointer>
#include <QString>
#include <QWidget>

#include <functional>
#include <memory>
#include <mutex>
#include <optional>

#include "ai_verb_transport.h"
#include "midigenesis/qt/cli_studio_route.h"

namespace mg::gui {

class CliSendPreviewDialog;

class CliRouteVerbTransport : public VerbTransport {
public:
    // Runs the preview dialog on the GUI thread and returns its outcome (nullopt: closed without sending). Empty: the
    // dialog is shown modally and closes itself when the send ends. Tests pass a runner that enters the readings and
    // presses Send.
    using PreviewRunner = std::function<std::optional<qt::CliSendOutcome>(CliSendPreviewDialog& dialog)>;
    // projectDir: the folder whose provider/claude-cli holds the records; it is <data dir>/projects/<project id> when
    // empty.
    CliRouteVerbTransport(std::shared_ptr<qt::CliStudioRoute> route, QString dataDir, PreviewRunner runner = {});

    QString label() const override;
    bool isMock() const override;
    VerbSendResult send(const ai::verbs::VerbRequest& request) override;
    void cancel() override;
    void recordOutcome(const ai::verbs::VerbOutcome& outcome) override;
    void setProject(const std::string& projectId, const QString& projectDir = {}) override;
    void setSongStored(bool stored) override;  // ruling 488
    void setAskingWindow(QWidget* window) override { asking_ = window; }
    ConsentMover consentMover() const override;

    QString projectDir() const;
    std::string projectId() const;

private:
    VerbSendResult runPreview(const ai::verbs::VerbRequest& request);

    std::shared_ptr<qt::CliStudioRoute> route_;
    QString dataDir_;
    PreviewRunner runner_;
    mutable std::mutex m_;
    std::string projectId_;
    QString projectDir_;
    bool songStored_ = true;  // ruling 488
    QPointer<QWidget> asking_;               // GUI thread
    QPointer<CliSendPreviewDialog> dialog_;  // while a preview is open (GUI thread)
};

// Installs the studio's verb backend: the route's transport while Claude Code is the chosen AI and connected, none
// otherwise (the panel then says no AI is connected; there is no default backend and no fallback).
void installCliVerbTransport(std::shared_ptr<qt::CliStudioRoute> route, QString dataDir,
                             CliRouteVerbTransport::PreviewRunner runner = {});

}  // namespace mg::gui
