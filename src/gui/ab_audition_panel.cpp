// MG-500 A/B audition panel.
#include "ab_audition_panel.h"

#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

using exporter::AbSide;

AbAuditionPanel::AbAuditionPanel(AbAuditionController* controller, QWidget* parent) : QWidget(parent), ab_(controller) {
    setObjectName("abAuditionPanel");
    setAccessibleName(tr("A/B audition"));
    auto* root = new QVBoxLayout(this);
    auto* row = new QHBoxLayout();
    play_ = new QPushButton(tr("&Play / pause"), this);
    play_->setObjectName("abAuditionPlay");
    play_->setAccessibleDescription(tr("Play or pause the side you are hearing"));
    hearA_ = new QPushButton(tr("Hear &A (original)"), this);
    hearA_->setObjectName("abAuditionHearA");
    hearA_->setAccessibleDescription(tr("Switch to the original at the same position"));
    hearA_->setCheckable(true);
    hearB_ = new QPushButton(tr("Hear &B (candidate)"), this);
    hearB_->setObjectName("abAuditionHearB");
    hearB_->setAccessibleDescription(tr("Switch to the candidate at the same position"));
    hearB_->setCheckable(true);
    toggle_ = new QPushButton(tr("S&witch A/B"), this);
    toggle_->setObjectName("abAuditionToggle");
    toggle_->setAccessibleDescription(tr("Switch between original and candidate at the same position (Ctrl+T)"));
    for (auto* b : {play_, hearA_, hearB_, toggle_}) row->addWidget(b);
    root->addLayout(row);
    state_ = new QLabel(this);
    state_->setObjectName("abAuditionState");
    state_->setAccessibleDescription(tr("Which side is playing and where"));
    state_->setWordWrap(true);
    root->addWidget(state_);
    aligned_ = new QPlainTextEdit(this);
    aligned_->setObjectName("abAuditionAligned");
    aligned_->setAccessibleName(tr("Candidate settings replaced by the original's for a fair comparison"));
    aligned_->setReadOnly(true);
    aligned_->setTabChangesFocus(true);
    root->addWidget(aligned_, 1);
    auto* shortcut = new QShortcut(QKeySequence(tr("Ctrl+T")), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut, &QShortcut::activated, this, [this] { ab_->toggle(); });
    connect(play_, &QPushButton::clicked, this, [this] {
        if (ab_->playing()) ab_->pause();
        else ab_->play();
    });
    connect(hearA_, &QPushButton::clicked, this, [this] { ab_->switchTo(AbSide::A); });
    connect(hearB_, &QPushButton::clicked, this, [this] { ab_->switchTo(AbSide::B); });
    connect(toggle_, &QPushButton::clicked, this, [this] { ab_->toggle(); });
    connect(ab_, &AbAuditionController::stateChanged, this, &AbAuditionPanel::refresh);
    exposeLabelTextTree(this);
    refresh();
}

void AbAuditionPanel::refresh() {
    const bool ready = ab_->loaded() && !ab_->stale();
    for (auto* b : {play_, hearA_, hearB_, toggle_}) b->setEnabled(ready);
    hearA_->setChecked(ab_->active() == AbSide::A);
    hearB_->setChecked(ab_->active() == AbSide::B);
    QString s = ab_->describe();
    if (!ab_->lastSwitch().isEmpty()) s += QLatin1Char(' ') + ab_->lastSwitch() + QLatin1Char('.');
    state_->setText(s);
    QString t;
    if (const auto* p = ab_->pair()) {
        if (p->aligned.empty() && p->onlyInB.empty()) t = tr("The candidate already uses the original's instruments, volumes and mix.");
        for (const auto& l : p->aligned) t += QString::fromStdString(l) + QLatin1Char('\n');
        for (const auto& l : p->onlyInB) t += QString::fromStdString(l) + QLatin1Char('\n');
    }
    aligned_->setPlainText(t);
}

QString AbAuditionPanel::stateText() const { return state_->text(); }
QString AbAuditionPanel::alignedText() const { return aligned_->toPlainText(); }

}  // namespace mg::gui
