#pragma once
// MG-590 persistent AI connection status in the Studio 2.0 shell: a status-bar widget showing "AI: offline",
// "AI: connecting to ...", "AI: connected, <provider>, <model>", "AI: paused (rate limit / budget limit), working offline"
// or "AI: error (...), working offline" as text (never colour alone), with a one-click Retry button while the studio
// works offline because of a provider failure. Every change the person must know about is posted to the MG-537 alert
// center (assertive for failures, polite otherwise). Retry emits retryRequested() for the SAME provider: the host runs
// a connection check; nothing is resent and no other provider is used. The state lives in mg::ai::ConnectionStatusMachine.
// Contract: specs/590-mg-590-connection-status-and-fallback/contracts/connection-status.md.
#include <QWidget>
#include <cstddef>
#include <functional>

#include "midigenesis/ai/connection_status.h"

class QLabel;
class QToolButton;

namespace mg::gui {

class ConnectionStatusIndicator : public QWidget {
    Q_OBJECT
public:
    // `post(text, assertive)`: the MG-537 alert center (AlertCenter::post with AlertKind::Provider).
    using AlertPoster = std::function<void(const QString& text, bool assertive)>;
    explicit ConnectionStatusIndicator(AlertPoster post, QWidget* parent = nullptr);

    const mg::ai::ConnectionStatus& status() const { return machine_.status(); }
    QString text() const;
    QToolButton* retryButton() const { return retry_; }
    QLabel* label() const { return label_; }
    // MG-4558: requests of the open song folder with no known outcome (never resent). The full text, tooltip and
    // accessible description end with "; N requests with no known outcome, not resent"; the compact text stays the state.
    void setUncertainCount(std::size_t n);
    std::size_t uncertainCount() const { return uncertain_; }
    // MG-4866: the cost limit had no room for the last request of the AI panel. Said beside the state, which belongs to the connected
    // provider and stays; not announced, since the panel says it.
    void setPanelLimitReached(bool reached);
    bool panelLimitReached() const { return panelLimit_; }

public slots:
    void onConnectRequested(int providerKind, const QString& providerLabel, const QString& model);
    void onConnected(const QString& model);
    void onFailure(const mg::ai::ProviderFailure& failure);
    void onBudgetStopped();
    void onWentOffline();
    // MG-3588: the Claude Code route is the connected AI: "Claude Code (subscription) <version>" and the model.
    void announceCliRoute(const QString& cliVersion, const QString& model);
    // The Retry button (also callable from a command): emits retryRequested when a retry is available.
    bool retry();

signals:
    void retryRequested(int providerKind);  // the host checks the SAME provider; never a resend
    void statusChanged();
    void retryLeavesFocus();  // MG-2559: a started retry is about to hide the Retry button that has the keyboard focus

private:
    void apply(const mg::ai::ConnectionTransition& t);
    mg::ai::ConnectionStatusMachine machine_;
    AlertPoster post_;
    QLabel* label_ = nullptr;
    QToolButton* retry_ = nullptr;
    QString full_;  // the whole status text (the label may show the compact form)
    std::size_t uncertain_ = 0;  // MG-4558
    bool panelLimit_ = false;  // MG-4866
    void refreshText();  // MG-4558: the texts from the state and the count
};

}  // namespace mg::gui
