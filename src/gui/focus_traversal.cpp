#include "focus_traversal.h"

#include "accessible_naming.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QDockWidget>
#include <QEvent>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTextEdit>

namespace mg::gui {

namespace {

void normalizeOne(QObject* o) {
    if (auto* p = qobject_cast<QPlainTextEdit*>(o)) p->setTabChangesFocus(true);
    else if (auto* t = qobject_cast<QTextEdit*>(o)) t->setTabChangesFocus(true);
    else if (auto* v = qobject_cast<QAbstractItemView*>(o)) v->setTabKeyNavigation(false);
}

bool isTarget(const QWidget* w, const QWidget* window) {
    return w->window() == window && w->isVisible() && w->isEnabled() && (w->focusPolicy() & Qt::TabFocus) == Qt::TabFocus &&
           !w->focusProxy();
}

bool inRoot(const QWidget* root, const QWidget* w) { return root == w || root->isAncestorOf(w); }

}  // namespace

FocusNavigator::FocusNavigator(QMainWindow* window) : QObject(window), window_(window) {
    normalizeTabKeys(window_);
    exposeLabelTextTree(window_);  // MG-529 naming policy
    qApp->installEventFilter(this);
}

FocusNavigator::~FocusNavigator() {
    if (qApp) qApp->removeEventFilter(this);
}

void FocusNavigator::normalizeTabKeys(QWidget* root) {
    if (!root) return;
    normalizeOne(root);
    for (QWidget* w : root->findChildren<QWidget*>()) normalizeOne(w);
}

bool FocusNavigator::belongsToWindow(const QWidget* w) const {
    for (const QWidget* p = w; p; p = p->parentWidget())
        if (p == window_) return true;
    return false;
}

bool FocusNavigator::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::Polish && watched->isWidgetType() && belongsToWindow(static_cast<QWidget*>(watched))) {
        normalizeOne(watched);
        exposeLabelText(static_cast<QWidget*>(watched));  // MG-529: labels speak their live text
    }
    return QObject::eventFilter(watched, event);
}

QList<FocusRegion> FocusNavigator::regions() const {
    QList<FocusRegion> out;
    const auto docks = window_->findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly);
    auto area = [&](Qt::DockWidgetArea a) {
        for (auto* d : docks)
            if (window_->dockWidgetArea(d) == a && !d->isFloating() && d->isVisible() && !d->visibleRegion().isEmpty() && d->widget())
                out.append({d->objectName(), d});
    };
    area(Qt::LeftDockWidgetArea);
    area(Qt::TopDockWidgetArea);
    if (QWidget* c = window_->centralWidget()) {
        if (auto* split = qobject_cast<QSplitter*>(c)) {
            for (int i = 0; i < split->count(); ++i)
                if (QWidget* w = split->widget(i); w && w->isVisible()) out.append({w->objectName(), w});
        } else if (c->isVisible()) {
            out.append({c->objectName(), c});
        }
    }
    area(Qt::RightDockWidgetArea);
    area(Qt::BottomDockWidgetArea);
    return out;
}

QList<QWidget*> FocusNavigator::tabSequence() const {
    QList<QWidget*> chain;
    QWidget* w = window_;
    for (int guard = 0; guard < 100000; ++guard) {
        w = w->nextInFocusChain();
        if (!w || w == window_) break;
        if (isTarget(w, window_)) chain.append(w);
    }
    QList<QWidget*> out;
    for (const auto& r : regions())
        for (QWidget* c : chain)
            if (inRoot(r.root, c) && !out.contains(c)) out.append(c);
    return out;
}

QString FocusNavigator::regionOf(const QWidget* w) const {
    if (!w) return {};
    for (const auto& r : regions())
        if (inRoot(r.root, w)) return r.id;
    return {};
}

bool FocusNavigator::focusNextPrev(bool next) {
    QWidget* fw = QApplication::focusWidget();
    if (!fw || fw->window() != window_) return false;
    const QList<QWidget*> seq = tabSequence();
    const auto i = seq.indexOf(fw);
    if (i < 0 || seq.size() < 2) return false;
    const auto n = seq.size();
    QWidget* target = seq[(i + (next ? 1 : n - 1)) % n];
    target->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    return true;
}

bool FocusNavigator::focusRegion(int delta) {
    const QList<FocusRegion> regs = regions();
    if (regs.isEmpty()) return false;
    if (QApplication::activeWindow() != window_) window_->activateWindow();  // e.g. F6 pressed in a floating panel
    const auto n = static_cast<int>(regs.size());
    const QString cur = regionOf(QApplication::focusWidget());
    int idx = -1;
    for (int i = 0; i < n; ++i)
        if (regs[i].id == cur) idx = i;
    const int to = idx < 0 ? (delta > 0 ? 0 : n - 1) : ((idx + delta) % n + n) % n;
    const QList<QWidget*> seq = tabSequence();
    for (QWidget* c : seq)
        if (inRoot(regs[to].root, c)) {
            c->setFocus(delta > 0 ? Qt::TabFocusReason : Qt::BacktabFocusReason);
            return true;
        }
    regs[to].root->setFocus(Qt::OtherFocusReason);
    return true;
}

}  // namespace mg::gui
