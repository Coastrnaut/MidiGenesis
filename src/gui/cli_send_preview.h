#pragma once
// MG-3588 US2: the send preview of the studio's Claude Code CLI route. Before every send it shows the exact outbound
// text (system prompt, a blank line, the user text; byte for byte, read-only), the model and CLI version, the calls left
// (personal cap; proof share in a proof run) and the person's five-hour and weekly usage readings with their source and
// age; it sends only when the person presses Send. Consent for the project (CLI version + model) is asked before the
// first send. The guard runs at Send (CliStudioRoute::check) and again immediately before the program starts (inside
// CliStudioRoute::send). A refusal shows its code and starts nothing; a send can be stopped while it runs; nothing is
// resent and no other AI runs in its place.
#include <QDialog>
#include <functional>
#include <memory>
#include <optional>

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
    // Send: consent (asked once per project/version/model), the guard, then the send. Returns the guard code shown
    // ("allow" when the send started; it runs on a worker thread unless setSynchronous(true)).
    QString pressSend();
    void pressStop();  // while sending: cancels (the attempt still counts once started)
    void setSynchronous(bool on) { synchronous_ = on; }
    // MG-3662: at Send, when no reading is fresh, read Claude Code's own usage report first (on by default). A hand
    // reading that is still fresh is used as it is.
    void setAutoUsageRead(bool on) { autoRead_ = on; }

    QString outboundText() const;
    QString readingText() const;
    QString callsLeftText() const;
    QString statusText() const;
    QString refusedCode() const { return refusedCode_; }  // the last refusal shown at Send ("" = none)
    QPushButton* sendButton() const { return send_; }
    const std::optional<qt::CliSendOutcome>& outcome() const { return outcome_; }
    const qt::CliSendPreview& preview() const { return preview_; }

signals:
    void sendFinished();  // outcome() is set

private:
    void refreshReading();
    void finish(qt::CliSendOutcome out);
    void setStatus(const QString& text);

    qt::CliStudioRoute& route_;
    qt::CliSendPreview preview_;
    ConsentAsk ask_;
    std::optional<mg::ai::UsageReading> reading_;
    bool autoRead_ = true;
    std::optional<qt::CliSendOutcome> outcome_;
    bool synchronous_ = false;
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
};

}  // namespace mg::gui
