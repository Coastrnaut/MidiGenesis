// MG-590 persistent AI connection status (see the header).
#include "connection_status_indicator.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <algorithm>

#include "midigenesis/qt/cli_studio_route.h"
#include "status_bar_fit.h"
#include "tab_stop.h"

namespace mg::gui {

ConnectionStatusIndicator::ConnectionStatusIndicator(AlertPoster post, QWidget* parent) : QWidget(parent), post_(std::move(post)) {
    setObjectName(QStringLiteral("aiConnectionStatus"));
    setAccessibleName(tr("AI connection status"));
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(4);
    label_ = new QLabel(this);
    label_->setObjectName(QStringLiteral("aiConnectionStatusText"));
    label_->setFocusPolicy(Qt::TabFocus);  // reachable with Tab, read by screen readers (like the save badge)
    label_->setAccessibleName(tr("AI connection"));
    retry_ = new QToolButton(this);
    retry_->setObjectName(QStringLiteral("aiConnectionRetry"));
    retry_->setText(tr("Retry"));
    retry_->setAccessibleName(tr("Retry the AI connection"));
    retry_->setToolTip(tr("Check the same AI provider again. Nothing is resent and no other provider is used."));
    retry_->setFocusPolicy(Qt::StrongFocus);
    retry_->setProperty(kTabStopAfterRegions, true);  // MG-2559: Tab reaches it while it is shown
    connect(retry_, &QToolButton::clicked, this, [this] { (void)retry(); });
    row->addWidget(label_);
    row->addWidget(retry_);
    apply(mg::ai::ConnectionTransition{true, machine_.status(), std::nullopt});
}

QString ConnectionStatusIndicator::text() const { return full_; }

void ConnectionStatusIndicator::setUncertainCount(std::size_t n) {
    if (n == uncertain_) return;
    uncertain_ = n;
    refreshText();
}

void ConnectionStatusIndicator::setPanelLimitReached(bool reached) {
    if (reached == panelLimit_) return;
    panelLimit_ = reached;
    refreshText();
}

void ConnectionStatusIndicator::refreshText() {
    const QString state = QString::fromStdString(mg::ai::connectionStatusText(machine_.status()));
    const QString text = QString::fromStdString(mg::ai::connectionStatusText(machine_.status(), uncertain_)) +  // MG-4558
                         (panelLimit_ ? tr("; AI panel: cost limit reached") : QString());
    full_ = text;
    // MG-536 follow-up: while the status bar is crowded (large text) only the state is shown ("AI: connected"); the
    // whole text stays in the tooltip and the accessible description.
    QString compact = state;
    const int cut = std::min(compact.indexOf(QLatin1Char(',')) < 0 ? int(compact.size()) : int(compact.indexOf(QLatin1Char(','))),
                             compact.indexOf(QStringLiteral(" (")) < 0 ? int(compact.size()) : int(compact.indexOf(QStringLiteral(" ("))));
    compact = compact.left(cut);
    setStatusBarTexts(label_, text, compact);
    setAccessibleDescription(text);
    setToolTip(text);
}

void ConnectionStatusIndicator::apply(const mg::ai::ConnectionTransition& t) {
    if (!t.changed) return;
    refreshText();
    retry_->setVisible(machine_.status().retryAvailable);
    retry_->setEnabled(machine_.status().retryAvailable);
    if (t.announcement && post_)
        post_(QString::fromStdString(t.announcement->text), t.announcement->level == mg::ai::AnnouncementLevel::Assertive);
    emit statusChanged();
    if (t.action == mg::ai::ConnectionAction::CheckConnection) emit retryRequested(static_cast<int>(machine_.status().provider));
}

void ConnectionStatusIndicator::onConnectRequested(int providerKind, const QString& providerLabel, const QString& model) {
    apply(machine_.connectRequested(static_cast<mg::ai::ProviderKind>(providerKind), providerLabel.toStdString(), model.toStdString()));
}
void ConnectionStatusIndicator::onConnected(const QString& model) { apply(machine_.connected(model.toStdString())); }
void ConnectionStatusIndicator::onFailure(const mg::ai::ProviderFailure& failure) { apply(machine_.failed(failure)); }
void ConnectionStatusIndicator::onBudgetStopped() { apply(machine_.budgetStopped()); }
void ConnectionStatusIndicator::onWentOffline() { apply(machine_.wentOffline()); }
void ConnectionStatusIndicator::announceCliRoute(const QString& cliVersion, const QString& model) {
    const QString label = QStringLiteral("%1 %2").arg(QString::fromUtf8(qt::kCliRouteLabel), cliVersion).trimmed();
    apply(machine_.connectRequested(mg::ai::ProviderKind::Claude, label.toStdString(), model.toStdString()));
    apply(machine_.connected(model.toStdString()));
}

bool ConnectionStatusIndicator::retry() {
    const auto t = machine_.retryRequested();
    if (t.changed && retry_->hasFocus()) emit retryLeavesFocus();
    apply(t);
    return t.changed;
}

}  // namespace mg::gui
