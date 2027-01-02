#include "focus_traversal.h"

#include "accessible_naming.h"
#include "panel_help.h"
#include "tab_stop.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QDockWidget>
#include <QEvent>
#include <QGroupBox>
#include <QKeyEvent>
#include <QLabel>
#include <QMainWindow>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTabBar>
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

// MG-3837: the position of the '&' in front of the access letter of a text, -1 when there is none ("&&" is a plain '&').
qsizetype accessMark(const QString& text) {
    for (qsizetype i = 0; i + 1 < text.size(); ++i) {
        if (text[i] != QLatin1Char('&')) continue;
        if (text[i + 1] != QLatin1Char('&') && !text[i + 1].isSpace()) return i;
        ++i;
    }
    return -1;
}

// The text without its access letter when `letters` has it; "Keep (&Z)" becomes "Keep".
QString withoutLetter(QString text, const QString& letters) {
    const qsizetype at = accessMark(text);
    if (at < 0 || !letters.contains(text[at + 1].toUpper())) return text;
    if (at > 0 && at + 2 < text.size() && text[at - 1] == QLatin1Char('(') && text[at + 2] == QLatin1Char(')')) {
        text.remove(at - 1, 4);
        return text.trimmed();
    }
    return text.remove(at, 1);
}

void freeLetters(QWidget* w, const QString& letters) {
    if (auto* button = qobject_cast<QAbstractButton*>(w)) {
        const QString text = withoutLetter(button->text(), letters);
        if (text == button->text()) return;
        const QKeySequence own = button->shortcut();
        const bool apart = own != QKeySequence::mnemonic(button->text());
        button->setText(text);  // also drops the shortcut
        if (apart) button->setShortcut(own);
    } else if (auto* label = qobject_cast<QLabel*>(w)) {
        if (!label->buddy() || Qt::mightBeRichText(label->text())) return;
        if (const QString text = withoutLetter(label->text(), letters); text != label->text()) label->setText(text);
    } else if (auto* group = qobject_cast<QGroupBox*>(w)) {
        if (const QString title = withoutLetter(group->title(), letters); title != group->title()) group->setTitle(title);
    } else if (auto* tabs = qobject_cast<QTabBar*>(w)) {
        for (int i = 0; i < tabs->count(); ++i)
            if (const QString text = withoutLetter(tabs->tabText(i), letters); text != tabs->tabText(i)) tabs->setTabText(i, text);
    }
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

// A dialog has its own window without a menu bar; a floating dock is still part of the main window.
bool FocusNavigator::sharesMenuBar(const QWidget* w) const {
    const QWidget* top = w->window();
    return top == window_ || (qobject_cast<const QDockWidget*>(top) && belongsToWindow(top));
}

QString FocusNavigator::menuLetters() const {
    QString letters;
    // The menu bar is a direct child of the window. It is looked up there, not through the window's layout, because a
    // child can be polished while the window is destroyed and its layout is already gone.
    if (const auto* bar = window_->findChild<QMenuBar*>(QString(), Qt::FindDirectChildrenOnly))
        for (const QAction* a : bar->actions())
            if (const qsizetype at = accessMark(a->text()); at >= 0) letters += a->text()[at + 1].toUpper();
    return letters;
}

void FocusNavigator::freeMenuLetters() {
    const QString letters = menuLetters();
    if (letters.isEmpty()) return;
    for (QWidget* w : window_->findChildren<QWidget*>())
        if (sharesMenuBar(w)) freeLetters(w, letters);
}

bool FocusNavigator::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::ShortcutOverride) {
        // Sent to the focused control before a key is looked up as a shortcut.
        const auto* key = static_cast<const QKeyEvent*>(event);
        if (key->modifiers() == Qt::AltModifier && key->key() >= Qt::Key_A && key->key() <= Qt::Key_Z &&
            menuLetters().contains(QChar(key->key())))
            freeMenuLetters();
    }
    if (event->type() == QEvent::Polish && watched->isWidgetType() && belongsToWindow(static_cast<QWidget*>(watched))) {
        normalizeOne(watched);
        exposeLabelText(static_cast<QWidget*>(watched));  // MG-529: labels speak their live text
        if (sharesMenuBar(static_cast<QWidget*>(watched))) freeLetters(static_cast<QWidget*>(watched), menuLetters());
        // MG-2787: a control added to a panel later (a table cell, a rebuilt row) gets its top-down Tab place too.
        for (QObject* p = watched->parent(); p; p = p->parent())
            if (auto* area = qobject_cast<PanelScrollArea*>(p)) {
                area->scheduleReadingOrder();
                break;
            }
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
    for (QWidget* c : chain)  // MG-2559: a control outside the regions that asks for a Tab stop comes last (Retry in the status bar)
        if (c->property(kTabStopAfterRegions).toBool() && !out.contains(c)) out.append(c);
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
    // MG-2787: a panel's help header comes first in Tab order; F6 still lands on the panel's own first control (the
    // header stays one Shift+Tab away), and on the header only when the panel has no other control.
    auto inHeader = [](QWidget* c) {
        for (QWidget* p = c; p; p = p->parentWidget())
            if (p->objectName() == QLatin1String("panelHelpHeader")) return true;
        return false;
    };
    for (const bool skipHeader : {true, false})
        for (QWidget* c : seq)
            if (inRoot(regs[to].root, c) && !(skipHeader && inHeader(c))) {
                c->setFocus(delta > 0 ? Qt::TabFocusReason : Qt::BacktabFocusReason);
                return true;
            }
    regs[to].root->setFocus(Qt::OtherFocusReason);
    return true;
}

}  // namespace mg::gui
