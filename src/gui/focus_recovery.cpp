// MG-1076 focus recovery (see focus_recovery.h and specs/1076-mg-1076-keyboard-journeys-focus-small-window).
#include "focus_recovery.h"

#include <QApplication>
#include <QEvent>
#include <QMainWindow>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>

namespace mg::gui {

namespace {
constexpr int kChainGuard = 5000;  // a focus chain longer than this is not walked further

bool tabTarget(const QWidget* w) { return FocusRecovery::usable(w) && (w->focusPolicy() & Qt::TabFocus) && !w->focusProxy(); }

QString nameOf(const QWidget* w) {
    if (!w) return QStringLiteral("(none)");
    return w->objectName().isEmpty() ? QString::fromLatin1(w->metaObject()->className()) : w->objectName();
}
}  // namespace

FocusRecovery::FocusRecovery(QMainWindow* window, WidgetFn currentPage, WidgetFn centreEditor)
    : QObject(window), window_(window), page_(std::move(currentPage)), centre_(std::move(centreEditor)) {
    setObjectName(QStringLiteral("focusRecovery"));
    connect(qApp, &QApplication::focusChanged, this, &FocusRecovery::onFocusChanged);
    if (QWidget* f = QApplication::focusWidget(); f && inWindow(f)) watch(f);
}

FocusRecovery::~FocusRecovery() {
    if (watched_) watched_->removeEventFilter(this);
}

bool FocusRecovery::usable(const QWidget* w) { return w && w->isVisible() && w->isEnabled(); }

bool FocusRecovery::inWindow(const QWidget* w) const { return w && window_ && w->window() == window_; }

QWidget* FocusRecovery::firstTabControl(QWidget* page) {
    if (!page) return nullptr;
    int guard = 0;
    for (QWidget* n = page->nextInFocusChain(); n && n != page && guard++ < kChainGuard; n = n->nextInFocusChain())
        if (page->isAncestorOf(n) && tabTarget(n)) return n;
    return nullptr;
}

QWidget* FocusRecovery::targetAfterLoss(QWidget* lost) const {
    QWidget* page = page_ ? page_() : nullptr;
    if (!page || !page->isVisible()) return nullptr;
    const bool lostInPage = lost && page->isAncestorOf(lost);
    // (1) the visible enabled default button nearest the lost control (its panel first, then the page)
    for (QWidget* a = lostInPage ? lost->parentWidget() : page; a; a = a->parentWidget()) {
        for (QPushButton* b : a->findChildren<QPushButton*>())
            if (b != lost && b->isDefault() && usable(b) && page->isAncestorOf(b)) return b;
        if (a == page) break;
    }
    // (2) the next visible enabled Tab control after the lost one, on the same page
    if (lostInPage) {
        int guard = 0;
        for (QWidget* n = lost->nextInFocusChain(); n && n != lost && guard++ < kChainGuard; n = n->nextInFocusChain())
            if (page->isAncestorOf(n) && tabTarget(n)) return n;
    }
    // (3) the page's centre editor
    if (QWidget* c = centre_ ? centre_() : nullptr; usable(c)) return c;
    return firstTabControl(page);
}

void FocusRecovery::recoverTo(QWidget* target, const QString& caseId) {
    explicit_ = target;
    case_ = caseId;
    lostName_ = nameOf(QApplication::focusWidget());
    pending_ = false;
    lost_ = nullptr;
    schedule();
}

void FocusRecovery::watch(QWidget* w) {
    if (watched_ == w) return;
    if (watched_) watched_->removeEventFilter(this);
    watched_ = w;
    if (w) w->installEventFilter(this);
}

bool FocusRecovery::eventFilter(QObject* watched, QEvent* event) {
    if (watched == watched_) {
        if (event->type() == QEvent::Hide) lose(watched_, QStringLiteral("hidden_by_state"));
        else if (event->type() == QEvent::EnabledChange && !watched_->isEnabled()) lose(watched_, QStringLiteral("hidden_by_state"));
    }
    return QObject::eventFilter(watched, event);
}

void FocusRecovery::lose(QWidget* lost, const QString& caseId) {
    if (!inWindow(lost) || explicit_) return;  // an explicit target already decides where focus goes
    lost_ = lost;
    lostName_ = nameOf(lost);
    case_ = caseId;
    pending_ = true;
    schedule();
}

void FocusRecovery::onFocusChanged(QWidget* old, QWidget* now) {
    if (now && inWindow(now)) {
        watch(now);
        // FR-005: a control that gets focus inside a scroll area is scrolled fully into view.
        for (QWidget* p = now->parentWidget(); p && p != window_; p = p->parentWidget())
            if (auto* sa = qobject_cast<QScrollArea*>(p); sa && sa->widget() && sa->widget()->isAncestorOf(now)) sa->ensureWidgetVisible(now, 0, 0);
        if (pending_ || explicit_) schedule();  // a recovery that waited for a dialog to close
    } else if (!now && old && inWindow(old) && window_->isActiveWindow()) {
        lose(old, QStringLiteral("focus_lost"));
    }
}

void FocusRecovery::schedule() {
    if (scheduled_) return;
    scheduled_ = true;
    QTimer::singleShot(0, this, [this] { run(); });
}

void FocusRecovery::run() {
    scheduled_ = false;
    if (!pending_ && !explicit_) return;
    // Never while the window is inactive or a modal dialog or popup is open: the recovery stays pending.
    if (!window_->isVisible() || !window_->isActiveWindow() || QApplication::activeModalWidget() || QApplication::activePopupWidget()) return;
    QWidget* focus = QApplication::focusWidget();
    QWidget* target = nullptr;
    if (explicit_) {
        target = usable(explicit_) ? explicit_.data() : targetAfterLoss(nullptr);
        explicit_ = nullptr;
    } else {
        pending_ = false;
        QWidget* lost = lost_;
        lost_ = nullptr;
        if (lost && usable(lost) && lost->window()->isVisible()) return;  // shown again (a window hide), nothing lost
        QWidget* page = page_ ? page_() : nullptr;
        const bool lostInPage = lost && page && page->isAncestorOf(lost);
        const bool focusOk = focus && inWindow(focus) && usable(focus) && focus != lost;
        // A control lost with its page or panel (workspace switch, closed dock) keeps a valid Qt choice.
        if (lostInPage || !focusOk) target = targetAfterLoss(lostInPage ? lost : nullptr);
    }
    if (!target) return;
    if (target != focus) target->setFocus(Qt::OtherFocusReason);
    last_ = QStringLiteral("%1: %2 -> %3").arg(case_, lostName_, nameOf(target));
}

}  // namespace mg::gui
