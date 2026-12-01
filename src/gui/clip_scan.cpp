// MG-534 clip scan. See clip_scan.h.
#include "clip_scan.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QTabBar>
#include <QWidget>

namespace mg::gui {

namespace {

QString pathOf(const QWidget* w, const QWidget* root) {
    QStringList parts;
    for (const QWidget* p = w; p && p != root; p = p->parentWidget())
        parts.prepend(p->objectName().isEmpty() ? QString::fromLatin1(p->metaObject()->className()) : p->objectName());
    return parts.join('/');
}

// Cell editors and index widgets inside item views follow the view's own geometry (they scroll with it). Plain scroll
// areas with resizable contents keep their contents at least at their minimum size, so those contents are judged.
bool insideScrollContents(const QWidget* w, const QWidget* root) {
    for (const QWidget* p = w->parentWidget(); p && p != root; p = p->parentWidget())
        if (auto* sa = qobject_cast<const QAbstractItemView*>(p->parentWidget()); sa && sa->viewport() == p) return true;
    return false;
}

bool judged(const QWidget* w) {
    if (qobject_cast<const QLabel*>(w)) {
        auto* l = static_cast<const QLabel*>(w);
        // MG-402: an eliding label (FitLabel) is judged like an eliding tab bar: drawn with an ellipsis, whole text kept
        // in its spoken name and tooltip.
        if (l->property("mgElides").toBool()) return false;
        return !l->text().isEmpty() && !l->wordWrap() && l->pixmap().isNull() && !l->text().contains('<');
    }
    return qobject_cast<const QAbstractButton*>(w) || qobject_cast<const QComboBox*>(w) || qobject_cast<const QLineEdit*>(w) ||
           qobject_cast<const QAbstractSpinBox*>(w) || qobject_cast<const QTabBar*>(w) || qobject_cast<const QMenuBar*>(w);
}

template <typename Fn>
void forEachJudged(QWidget* root, Fn fn) {
    for (QWidget* w : root->findChildren<QWidget*>()) {
        if (!w->isVisibleTo(root) || !w->isVisible() || w->width() <= 0 || w->height() <= 0) continue;
        if (!judged(w) || insideScrollContents(w, root)) continue;
        // Internals of compound controls (the spin box's line edit, combo box editors) are covered by their parent.
        // So are a tab bar's own scroll arrows (sized by the style, shown only when the tabs overflow).
        if (qobject_cast<QAbstractSpinBox*>(w->parentWidget()) || qobject_cast<QComboBox*>(w->parentWidget()) ||
            qobject_cast<QTabBar*>(w->parentWidget()))
            continue;
        fn(w);
    }
}

}  // namespace

QList<ClipFinding> clipFindings(QWidget* root) {
    QList<ClipFinding> out;
    forEachJudged(root, [&](QWidget* w) {
        if (auto* l = qobject_cast<QLabel*>(w)) {
            const QSize text = l->fontMetrics().size(Qt::TextShowMnemonic, l->text());
            const QMargins m = l->contentsMargins();
            const int needW = text.width() + m.left() + m.right() + 2 * l->margin();
            if (l->width() < needW) out << ClipFinding{pathOf(w, root), l->size(), QSize(needW, text.height()), QStringLiteral("text wider than label")};
            return;
        }
        if (auto* tb = qobject_cast<QTabBar*>(w)) {
            if (tb->elideMode() != Qt::ElideNone || tb->usesScrollButtons()) return;  // eliding or scrolling tabs are not clipped
        }
        const QSize need = w->minimumSizeHint();
        if (need.isValid() && (w->width() < need.width() || w->height() < need.height()))
            out << ClipFinding{pathOf(w, root), w->size(), need, QStringLiteral("below minimum size")};
    });
    return out;
}

int clipScannedCount(QWidget* root) {
    int n = 0;
    forEachJudged(root, [&](QWidget*) { ++n; });
    return n;
}

}  // namespace mg::gui
