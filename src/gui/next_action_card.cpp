#include "next_action_card.h"

#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>

namespace mg::gui {

NextActionCard::NextActionCard(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions, mg::ws::RequestJournal& journal, QWidget* parent)
    : QWidget(parent), song_(song), sessions_(sessions), journal_(journal) {
    setObjectName("nextActionCard");
    setAccessibleName(tr("Next step"));
    auto* layout = new QVBoxLayout(this);
    headline_ = new QLabel(tr("No session chosen."), this);
    headline_->setWordWrap(true);
    headline_->setObjectName("nextActionHeadline");
    headline_->setAccessibleName(tr("Next step"));
    headline_->setFocusPolicy(Qt::TabFocus);
    headline_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
    layout->addWidget(headline_);
    counts_ = new QLabel(this);
    counts_->setObjectName("nextActionCounts");
    counts_->setAccessibleName(tr("Task counts"));
    counts_->setAccessibleDescription(tr("Actual numbers of finished and unfinished tasks; no time estimate"));
    layout->addWidget(counts_);
    auto* label = new QLabel(tr("&Waiting tasks:"), this);
    blocked_ = new QListWidget(this);
    blocked_->setObjectName("nextActionBlocked");
    blocked_->setAccessibleName(tr("Waiting tasks"));
    blocked_->setAccessibleDescription(tr("Each unfinished task that cannot start yet and the tasks it waits for"));
    label->setBuddy(blocked_);
    layout->addWidget(label);
    layout->addWidget(blocked_);
}

void NextActionCard::setSession(const mg::ws::SessionId& session) {
    session_ = session;
    refresh();
}

void NextActionCard::refresh() {
    if (!session_) return;
    auto v = mg::orch::nextAction(song_, sessions_, journal_, *session_);
    blocked_->clear();
    if (!v.ok()) {
        view_.reset();
        headline_->setText(tr("The next step could not be determined: %1").arg(QString::fromStdString(v.error().message)));
        headline_->setAccessibleDescription(headline_->text());
        counts_->clear();
        return;
    }
    view_ = v.value();
    const QString who = v.value().personAction ? tr("Your step: ") : tr("Next: ");
    headline_->setText(who + QString::fromStdString(v.value().text));
    headline_->setAccessibleDescription(headline_->text());
    counts_->setText(QString::fromStdString(v.value().countsText));
    for (const auto& b : v.value().blocked)
        blocked_->addItem(QStringLiteral("%1: %2").arg(QString::fromStdString(b.key), QString::fromStdString(b.reason)));
    if (v.value().blocked.empty()) blocked_->addItem(tr("No task is waiting for another task."));
}

QString NextActionCard::headline() const { return headline_->text(); }
QString NextActionCard::countsText() const { return counts_->text(); }
QStringList NextActionCard::blockedTexts() const {
    QStringList out;
    for (int i = 0; i < blocked_->count(); ++i) out << blocked_->item(i)->text();
    return out;
}

}  // namespace mg::gui
