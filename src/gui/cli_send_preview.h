#pragma once
// MG-3588 US2: the send preview of the studio's Claude Code CLI route. Before every send it shows the exact outbound
// text (system prompt, a blank line, the user text; byte for byte, read-only), the model and CLI version, the calls left
// (personal cap; proof share in a proof run) and the person's five-hour and weekly usage readings with their source and
// age; it sends only when the person presses Send. Consent for the project (CLI version + model) is asked before the
// first send. The guard runs at Send (CliStudioRoute::check) and again immediately before the program starts (inside
// CliStudioRoute::send). MG-4439: the usage is read when the window opens (once the project has the consent) and shown before Send
// can send; a press that has to read it shows it and sends nothing. A refusal shows its code and starts nothing; a send can be stopped while it runs; nothing is
// resent and no other AI runs in its place.
#include <QDialog>
#include <functional>
#include <memory>
#include <optional>
#include <thread>

#include "midigenesis/qt/cli_studio_route.h"

class QDoubleSpinBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTimer;

namespace mg::gui {

class NetworkModeButton;

class CliSendPreviewDialog : public QDialog {
    Q_OBJECT
public:
    // Asks the person to accept the consent wording; true when accepted. Empty: a modal question box.
    using ConsentAsk = std::function<bool(const QString& wording)>;
    CliSendPreviewDialog(qt::CliStudioRoute& route, qt::CliSendPreview preview, QWidget* parent = nullptr, ConsentAsk ask = {});
    ~CliSendPreviewDialog() override;

    // Enters both readings now (source "entered"); the same as typing them and pressing "Use these readings".
    void enterReading(double fiveHourPercent, double weeklyPercent);
    // Send: consent (asked once per project/version/model), a usage reading if none is shown that still counts (then
    // "usage.reading", or "usage.shown" with setSynchronous(true), and nothing is sent), the guard, then the send. Returns the guard code shown
    // ("allow" when the send started; it runs on a worker thread unless setSynchronous(true)).
    QString pressSend();
    void pressStop();  // while sending: cancels (the attempt still counts once started)
    void setSynchronous(bool on) { synchronous_ = on; }
    // MG-3662: when no reading is fresh, read Claude Code's own usage report (on by default). A hand reading that is
    // still fresh is used as it is.
    void setAutoUsageRead(bool on);
    // MG-4740: asked when Send is pressed, after every other question; an error starts nothing and is shown as the refusal.
    void setLastCheck(std::function<Status()> check) { lastCheck_ = std::move(check); }

    QString outboundText() const;
    QString readingText() const;
    QString callsLeftText() const;
    QString statusText() const;
    QString refusedCode() const { return refusedCode_; }  // the last refusal shown at Send ("" = none)
    QPushButton* sendButton() const { return send_; }
    const std::optional<qt::CliSendOutcome>& outcome() const { return *outcome_; }
    // MG-4936: the same outcome, readable after the window is gone; set also when the window was destroyed during a send.
    std::shared_ptr<const std::optional<qt::CliSendOutcome>> sharedOutcome() const { return outcome_; }
    bool sendRuns() const;  // Send was pressed and the send has not ended, also before Claude Code has started
    const qt::CliSendPreview& preview() const { return preview_; }

    // Escape, the window's close button and Cancel. MG-4936 (ruling 324): while a send runs the window stays and names Stop.
    void reject() override;

signals:
    void sendFinished();  // outcome() is set

protected:
    void showEvent(QShowEvent* event) override;

private:
    void refreshReading();
    bool usageDue() const;             // no shown reading that still counts, and Claude Code can be asked
    bool limitHeld() const;            // MG-4858: a refused limit holds this login's sends
    QString readUsage(bool pressed);   // `pressed`: the person pressed Send, so a failure is a refusal of that press
    void usageCame(const Result<mg::ai::UsageReading>& r, bool pressed);
    void endReading();                 // stops a running reading and waits for its end; its result is not used
    void finish(qt::CliSendOutcome out);
    void setStatus(const QString& text);
    QString sendingText() const;
    void silence(bool outputCame);  // MG-4999: on the window's thread
    void sayStatus(const QString& text, bool interrupts);  // MG-4866: shown and announced

    qt::CliStudioRoute& route_;
    qt::CliSendPreview preview_;
    ConsentAsk ask_;
    std::function<Status()> lastCheck_;
    std::optional<mg::ai::UsageReading> reading_;
    QString usageFailure_;  // why the last reading gave no figures ("code: reason"; "" = it did, or none was tried)
    bool autoRead_ = true;
    bool limitRead_ = false;  // MG-4858: the figures shown were read past a refused limit, and no refusal was shown since
    std::shared_ptr<std::optional<qt::CliSendOutcome>> outcome_ = std::make_shared<std::optional<qt::CliSendOutcome>>();
    bool synchronous_ = false;
    bool stopAsked_ = false;         // Stop was pressed: a stop before Claude Code has started is lost, so it is repeated
    QString refusedCode_;
    QPlainTextEdit* text_ = nullptr;
    QDoubleSpinBox* five_ = nullptr;
    QDoubleSpinBox* week_ = nullptr;
    QLabel* reading_label_ = nullptr;
    QLabel* calls_ = nullptr;
    QLabel* status_ = nullptr;
    NetworkModeButton* openNetworkMode_ = nullptr;  // MG-4279: under a "Local only" refusal
    QPushButton* send_ = nullptr;
    QPushButton* stop_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QTimer* ageTimer_ = nullptr;
    std::shared_ptr<struct CliSendJob> job_;
    std::thread sendWorker_, usageWorker_;  // joined by this window only (MG-4936)
    std::shared_ptr<struct CliUsageJob> usageJob_;  // set while the usage is being read
};

}  // namespace mg::gui
