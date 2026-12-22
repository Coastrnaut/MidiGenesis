// MG-500 A/B audition panel.
#include "ab_audition_panel.h"

#include <QAccessible>
#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QSignalBlocker>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QShortcut>
#include <QFormLayout>
#include <QSpinBox>
#include <QVBoxLayout>

#include "accessible_naming.h"

#include <algorithm>
#include <utility>

namespace mg::gui {

using exporter::AbSide;

AbAuditionPanel::AbAuditionPanel(AbAuditionController* controller, QWidget* parent) : QWidget(parent), ab_(controller) {
    setObjectName("abAuditionPanel");
    setAccessibleName(tr("A/B audition"));
    auto* root = new QVBoxLayout(this);
    auto* row = new QHBoxLayout();
    play_ = new QPushButton(tr("&Play / pause"), this);
    play_->setObjectName("abAuditionPlay");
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
    stop_ = new QPushButton(tr("&Stop"), this);
    stop_->setObjectName("abAuditionStop");
    cancel_ = new QPushButton(tr("&Quit preview"), this);
    cancel_->setObjectName("abAuditionCancel");
    cancel_->setAccessibleName(tr("Cancel preview"));
    cancel_->setAccessibleDescription(tr("Cancel the preview: stop and clear it, nothing stays loaded (Alt+Q or Escape)"));
    for (auto* b : {play_, hearA_, hearB_, toggle_, stop_, cancel_}) row->addWidget(b);
    root->addLayout(row);
    auto* acceptRow = new QHBoxLayout();
    acceptButton_ = new QPushButton(tr("Accept the candidate..."), this);
    acceptButton_->setObjectName("abAuditionAccept");
    acceptButton_->setAccessibleName(tr("Accept the candidate (side B)"));
    acceptRow->addWidget(acceptButton_);
    keys_ = new QLabel(this);
    keys_->setObjectName("abAuditionKeys");
    keys_->setAccessibleDescription(tr("Keys that work while the focus is in this panel"));
    keys_->setWordWrap(true);
    acceptRow->addWidget(keys_, 1);
    root->addLayout(acceptRow);
    outcome_ = new QLabel(this);
    outcome_->setObjectName("abAuditionOutcome");
    outcome_->setAccessibleDescription(tr("What happened to the candidate"));
    outcome_->setWordWrap(true);
    root->addWidget(outcome_);
    auto* startForm = new QFormLayout();
    startBar_ = new QSpinBox(this);
    startBar_->setObjectName("abAuditionStartBar");
    startBar_->setRange(1, 9999);
    startBar_->setValue(1);
    startBar_->setAccessibleName(tr("Start at bar"));
    startBar_->setAccessibleDescription(tr("Both sides start at the first beat of this bar"));
    startForm->addRow(tr("Start at bar n&umber"), startBar_);
    alignment_ = new QComboBox(this);
    alignment_->setObjectName("abAuditionAlignment");
    alignment_->addItem(tr("Same bar and beat"), int(exporter::AbAlignment::BarBeat));
    alignment_->addItem(tr("Same elapsed time"), int(exporter::AbAlignment::ElapsedTime));
    alignment_->setAccessibleName(tr("Keep when switching"));
    alignment_->setAccessibleDescription(
        tr("What stays the same when you switch between A and B: the bar and beat, or the time since the start of the song. It applies from the next switch."));
    startForm->addRow(tr("Keep when switching (&Z)"), alignment_);
    root->addLayout(startForm);
    state_ = new QLabel(this);
    state_->setObjectName("abAuditionState");
    state_->setAccessibleDescription(tr("Which side is playing and where"));
    state_->setWordWrap(true);
    root->addWidget(state_);
    // MG-1389: the judge reading of this pair in words (mg::orch::judgeDecisionText); read-only, reachable by Tab.
    judge_ = new QLabel(this);
    judge_->setObjectName("abAuditionJudge");
    judge_->setAccessibleDescription(tr("Judge reading of this pair"));  // a label speaks its own text (exposeLabelText)
    judge_->setWordWrap(true);
    judge_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    judge_->setFocusPolicy(Qt::TabFocus);
    root->addWidget(judge_);
    auto* loopForm = new QFormLayout();
    auto spin = [this](int lo, int hi, int value, const QString& name) {
        auto* sb = new QSpinBox(this);
        sb->setRange(lo, hi);
        sb->setValue(value);
        sb->setAccessibleName(name);
        return sb;
    };
    loopFrom_ = spin(1, 1, 1, tr("Loop from bar"));
    loopFrom_->setObjectName("abAuditionLoopFrom");
    loopTo_ = spin(1, 1, 1, tr("Loop to bar"));
    loopTo_->setObjectName("abAuditionLoopTo");
    leadIn_ = spin(0, transport::kMaxLeadBars, 1, tr("Bars of lead-in before the loop"));
    leadIn_->setObjectName("abAuditionLeadIn");
    leadOut_ = spin(0, transport::kMaxLeadBars, 1, tr("Bars of lead-out after the loop"));
    leadOut_->setObjectName("abAuditionLeadOut");
    loopForm->addRow(tr("Loop fro&m bar"), loopFrom_);
    loopForm->addRow(tr("Loop to ba&r"), loopTo_);
    loopForm->addRow(tr("Lead-&in bars"), leadIn_);
    loopForm->addRow(tr("Lead-&out bars"), leadOut_);
    root->addLayout(loopForm);
    auto* loopRow = new QHBoxLayout();
    loopApply_ = new QPushButton(tr("&Loop these bars"), this);
    loopApply_->setObjectName("abAuditionLoopApply");
    loopApply_->setAccessibleDescription(tr("Loop the chosen bars with the lead-in and lead-out"));
    loopClear_ = new QPushButton(tr("&Clear loop"), this);
    loopClear_->setObjectName("abAuditionLoopClear");
    loopClear_->setAccessibleDescription(tr("Stop looping; nothing else changes"));
    loopRow->addWidget(loopApply_);
    loopRow->addWidget(loopClear_);
    loopRow->addStretch(1);
    root->addLayout(loopRow);
    aligned_ = new QPlainTextEdit(this);
    aligned_->setObjectName("abAuditionAligned");
    aligned_->setAccessibleName(tr("Candidate settings replaced by the original's for a fair comparison"));
    aligned_->setReadOnly(true);
    aligned_->setTabChangesFocus(true);
    root->addWidget(aligned_, 1);
    auto playOrPause = [this] {
        if (ab_->playing()) ab_->pause();
        else ab_->play();
    };
    toggleKey_ = addKey("compare.abToggle", tr("Compare dock A/B: Switch A/B"), QKeySequence(tr("Ctrl+T")), [this] { ab_->toggle(); });
    playKey_ = addKey("compare.abPlay", tr("Compare dock A/B: Play or pause"), QKeySequence(tr("Ctrl+P")), playOrPause);
    stopKey_ = addKey("compare.abStop", tr("Compare dock A/B: Stop"), QKeySequence(tr("Ctrl+.")), [this] { ab_->stop(); });
    acceptKey_ = addKey("compare.abAccept", tr("Compare dock A/B: Accept the candidate"), QKeySequence(tr("Ctrl+Shift+A")),
                        [this] { requestAccept(); });
    connect(acceptButton_, &QPushButton::clicked, this, [this] { requestAccept(); });
    connect(play_, &QPushButton::clicked, this, playOrPause);
    connect(hearA_, &QPushButton::clicked, this, [this] { ab_->switchTo(AbSide::A); });
    connect(hearB_, &QPushButton::clicked, this, [this] { ab_->switchTo(AbSide::B); });
    connect(toggle_, &QPushButton::clicked, this, [this] { ab_->toggle(); });
    connect(loopApply_, &QPushButton::clicked, this, [this] {
        auto st = ab_->setLoopRegion(loopFrom_->value(), loopTo_->value(), leadIn_->value(), leadOut_->value());
        if (!st.ok()) state_->setText(tr("Loop not changed: %1").arg(QString::fromStdString(st.error().message)));
    });
    connect(loopClear_, &QPushButton::clicked, this, [this] { ab_->clearLoop(); });
    connect(stop_, &QPushButton::clicked, this, [this] { ab_->stop(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { ab_->cancel(); });
    connect(startBar_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int bar) {
        if (bar == ab_->startBar()) return;
        auto st = ab_->setStartBar(bar);
        if (!st.ok()) {
            refusal_ = tr("Start bar not changed (still bar %1): %2.").arg(ab_->startBar()).arg(QString::fromStdString(st.error().message));
            refresh();
        }
    });
    connect(alignment_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int i) { ab_->setAlignment(static_cast<exporter::AbAlignment>(alignment_->itemData(i).toInt())); });
    connect(ab_, &AbAuditionController::stateChanged, this, &AbAuditionPanel::refresh);
    exposeLabelTextTree(this);
    acceptWhy_ = tr("Open a candidate in the Candidates tab first.");
    showKeys();
    refresh();
}

QShortcut* AbAuditionPanel::addKey(const char* id, const QString& label, const QKeySequence& key, std::function<void()> run) {
    auto* shortcut = new QShortcut(key, this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    // Listed in the keyboard action map (MG-527) under this id; the host adds the scope of its dock.
    shortcut->setProperty("mgKeyId", QString::fromLatin1(id));
    shortcut->setProperty("mgKeyLabel", label);
    connect(shortcut, &QShortcut::activated, this, std::move(run));
    return shortcut;
}

void AbAuditionPanel::listenOnly(const QString& idPrefix, const QString& where, const QString& scope, const QString& nameA, const QString& nameB) {
    delete std::exchange(acceptKey_, nullptr);
    acceptAvailable_ = false;
    acceptButton_->hide();
    outcome_->hide();
    struct Key { QShortcut* key; const char* id; QString what; };
    for (const Key& k : {Key{toggleKey_, ".abToggle", tr("Switch A/B")}, Key{playKey_, ".abPlay", tr("Play or pause")}, Key{stopKey_, ".abStop", tr("Stop")}}) {
        k.key->setProperty("mgKeyId", idPrefix + QLatin1String(k.id));
        k.key->setProperty("mgKeyLabel", QStringLiteral("%1: %2").arg(where, k.what));
        k.key->setProperty("mgKeyScope", scope);
    }
    hearA_->setText(tr("Hear &A (%1)").arg(nameA));
    hearB_->setText(tr("Hear &B (%1)").arg(nameB));
    hearA_->setAccessibleDescription(tr("Switch to %1 at the same position").arg(nameA));
    hearB_->setAccessibleDescription(tr("Switch to %1 at the same position").arg(nameB));
    aligned_->hide();  // both sides are the same song: there are no settings to replace
    refresh();
}

void AbAuditionPanel::showKeys() {
    auto keyOf = [](const QShortcut* s) {
        const QString key = s->key().toString(QKeySequence::NativeText);
        return key.isEmpty() ? AbAuditionPanel::tr("no key") : key;
    };
    const QString play = keyOf(playKey_), swap = keyOf(toggleKey_), stop = keyOf(stopKey_);
    keys_->setText(acceptKey_ ? tr("Keys in this panel: play or pause %1, switch A/B %2, stop %3, accept %4.").arg(play, swap, stop, keyOf(acceptKey_))
                              : tr("Keys in this panel: play or pause %1, switch A/B %2, stop %3.").arg(play, swap, stop));
    play_->setAccessibleDescription(tr("Play or pause the side you are hearing (%1)").arg(play));
    toggle_->setAccessibleDescription(tr("Switch between original and candidate at the same position (%1)").arg(swap));
    stop_->setAccessibleDescription(
        tr("Stop: release every sounding note, send all-notes-off and go back to the start bar (%1)").arg(stop));
    if (!acceptKey_) return;  // MG-3794: listen only
    const QString accept = keyOf(acceptKey_);
    const QString what = tr("Work out the result, ask, and add the candidate's changes to your song as one new version (%1)").arg(accept);
    acceptButton_->setAccessibleDescription(acceptButton_->isEnabled() ? what : tr("%1. Not available: %2").arg(what, acceptWhy_));
    acceptButton_->setToolTip(acceptButton_->accessibleDescription());
}

void AbAuditionPanel::setAcceptState(bool available, const QString& why) {
    acceptAvailable_ = available;
    acceptWhy_ = why;
    outcome_->clear();
    refresh();
}

void AbAuditionPanel::setOutcome(const QString& text) {
    outcome_->setText(text);
    if (text.isEmpty() || !QAccessible::isActive()) return;
    QAccessibleAnnouncementEvent ev(outcome_, text);
    ev.setPoliteness(QAccessible::AnnouncementPoliteness::Polite);
    QAccessible::updateAccessibility(&ev);
}

void AbAuditionPanel::requestAccept() {
    if (!ab_->loaded()) {
        setOutcome(tr("Nothing was changed. Open a candidate in the Candidates tab first."));
        return;
    }
    if (!acceptAvailable_ || !accept_) {
        setOutcome(tr("Nothing was changed. %1").arg(acceptWhy_));
        return;
    }
    const QPointer<AbAuditionPanel> self(this);
    const auto accept = accept_;  // held here: the panel can be closed while the question is open
    const QString outcome = accept();
    if (self) setOutcome(outcome);
}

void AbAuditionPanel::refresh() {
    const bool ready = ab_->loaded() && !ab_->stale();
    for (auto* b : {play_, hearA_, hearB_, toggle_, loopApply_, loopClear_}) b->setEnabled(ready);
    startBar_->setEnabled(ready);
    acceptButton_->setEnabled(ab_->loaded() && acceptAvailable_);
    showKeys();
    stop_->setEnabled(ab_->loaded());    // also when stale: stop still releases notes
    cancel_->setEnabled(ab_->loaded());
    {
        const QSignalBlocker block(startBar_);
        startBar_->setValue(ab_->startBar());
    }
    {
        const QSignalBlocker block(alignment_);
        alignment_->setCurrentIndex(alignment_->findData(int(ab_->alignment())));
    }
    const int bars = ready ? std::max(1, ab_->activeSong().totalBars()) : 1;
    loopFrom_->setMaximum(bars);
    loopTo_->setMaximum(bars);
    hearA_->setChecked(ab_->active() == AbSide::A);
    hearB_->setChecked(ab_->active() == AbSide::B);
    QString s = ab_->describe();
    if (!ab_->lastSwitch().isEmpty()) s += QLatin1Char(' ') + ab_->lastSwitch() + QLatin1Char('.');
    // MG-1073: start bar, state word and released notes in words.
    if (ab_->loaded()) s += QLatin1Char(' ') + tr("From bar %1; %2.").arg(ab_->startBar()).arg(ab_->stateWord());
    else s += QLatin1Char(' ') + tr("State: %1; Play is unavailable: nothing loaded.").arg(ab_->stateWord());
    if (ab_->lastReleaseCount() > 0 || !ab_->lastAllNotesOff().empty())
        s += QLatin1Char(' ') + tr("Released %1 note(s)").arg(ab_->lastReleaseCount()) +
             (ab_->lastAllNotesOff().empty() ? QString() : tr(", all-notes-off sent")) + QLatin1Char('.');
    if (!ab_->lastOutputError().isEmpty())
        s += QLatin1Char(' ') + tr("External output error: %1; the in-app stop was completed.").arg(ab_->lastOutputError());
    if (!refusal_.isEmpty()) {
        s += QLatin1Char(' ') + refusal_;
        refusal_.clear();
    }
    state_->setText(s);
    QString t;
    const auto* loadedPair = ab_->pair();
    const QString loadedKey = loadedPair ? QString::fromStdString(loadedPair->keyB) : QString();
    if (judgeKey_ != loadedKey) {  // MG-1389: another pair is loaded: the old reading no longer applies
        judgeKey_ = loadedKey;
        judgeDecision_.reset();
        judgePair_.clear();
    }
    judge_->setText(QString::fromStdString(
        orch::judgeDecisionText(judgeDecision_ ? &*judgeDecision_ : nullptr, judgePair_.toStdString())));
    if (const auto* p = loadedPair) {
        // MG-1389: which render is raw and which aligned, then what was changed.
        for (const auto& l : exporter::abRenderLabels(*p)) t += QString::fromStdString(l) + QLatin1Char('\n');
        if (p->aligned.empty() && p->onlyInB.empty()) t += tr("The candidate already uses the original's instruments, volumes and mix.");
        for (const auto& l : p->aligned) t += QString::fromStdString(l) + QLatin1Char('\n');
        for (const auto& l : p->onlyInB) t += QString::fromStdString(l) + QLatin1Char('\n');
    }
    aligned_->setPlainText(t);
}

void AbAuditionPanel::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape && ab_->loaded()) {
        ab_->cancel();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AbAuditionPanel::changeEvent(QEvent* event) {
    if (event->type() == QEvent::ActivationChange && acceptKey_) showKeys();
    QWidget::changeEvent(event);
}

void AbAuditionPanel::showEvent(QShowEvent* event) {
    showKeys();
    QWidget::showEvent(event);
}

QString AbAuditionPanel::outcomeText() const { return outcome_->text(); }
QString AbAuditionPanel::keysText() const { return keys_->text(); }
QString AbAuditionPanel::stateText() const { return state_->text(); }
QString AbAuditionPanel::alignedText() const { return aligned_->toPlainText(); }
QString AbAuditionPanel::judgeText() const { return judge_->text(); }

void AbAuditionPanel::setJudgeDecision(std::optional<orch::PairDecision> decision, const QString& pairId) {
    const auto* p = ab_->pair();
    judgeKey_ = p ? QString::fromStdString(p->keyB) : QString();
    judgeDecision_ = std::move(decision);
    judgePair_ = pairId;
    refresh();
}

}  // namespace mg::gui
