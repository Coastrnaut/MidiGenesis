#include "accessible_naming.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QComboBox>
#include <QDialog>
#include <QDockWidget>
#include <QGroupBox>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTabBar>
#include <QTableView>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTreeView>

namespace mg::gui {

namespace {

const QStringList& roleWords() {
    static const QStringList w{"button", "check box", "checkbox", "combo box", "edit", "list", "table", "slider", "spin box", "tab"};
    return w;
}

bool isInternal(const QWidget* w) {
    if (w->objectName().startsWith(QStringLiteral("qt_"))) return true;
    if (qobject_cast<const QScrollBar*>(w) || qobject_cast<const QHeaderView*>(w)) return true;
    if (w->inherits("QDockWidgetTitleButton") || w->inherits("QTableCornerButton")) return true;
    const QWidget* p = w->parentWidget();
    if (p && (qobject_cast<const QAbstractSpinBox*>(p) || qobject_cast<const QComboBox*>(p) || p->inherits("QKeySequenceEdit"))) return true;
    return false;
}

QString ownerOf(const QWidget* w) {
    for (const QWidget* p = w; p; p = p->parentWidget()) {
        if (auto* d = qobject_cast<const QDockWidget*>(p)) return QStringLiteral("dock:") + d->objectName();
        if (p->isWindow()) return p->objectName().isEmpty() ? QString::fromLatin1(p->metaObject()->className()) : p->objectName();
    }
    return QStringLiteral("window");
}

QString shortClass(const QWidget* w) {
    QString c = QString::fromLatin1(w->metaObject()->className());
    const auto k = c.lastIndexOf(QStringLiteral("::"));
    return k >= 0 ? c.mid(k + 2) : c;
}

QString pathOf(QWidget* w) {
    QString id = w->objectName();
    if (id.isEmpty()) {
        if (auto* b = qobject_cast<QAbstractButton*>(w)) id = b->text();
        if (id.isEmpty()) id = spokenName(w);
        id = id.left(40);
    }
    return ownerOf(w) + QLatin1Char('/') + shortClass(w) + QLatin1Char(':') + id;
}

bool hasLetter(const QString& s) {
    for (const QChar c : s)
        if (c.isLetter()) return true;
    return false;
}

QString plainText(const QString& t) {
    return (Qt::mightBeRichText(t) ? QTextDocumentFragment::fromHtml(t).toPlainText() : t).simplified();
}

void checkName(QWidget* w, const QString& name, const QString& rulePrefix, QList<NamingDefect>& out) {
    const QString path = pathOf(w);
    if (name.isEmpty()) { out.append({rulePrefix + QStringLiteral("missing"), path, name, QStringLiteral("no spoken name")}); return; }
    if (name.size() < 2 || !hasLetter(name)) out.append({rulePrefix + QStringLiteral("weak"), path, name, QStringLiteral("name is a symbol or too short")});
    static const QRegularExpression mnemonic(QStringLiteral("(?<!&)&(?!&)"));
    if (mnemonic.match(name).hasMatch()) out.append({QStringLiteral("name.mnemonic"), path, name, QStringLiteral("access-key marker in the name")});
    const QString lower = name.toLower();
    for (const QString& r : roleWords())
        if (lower == r || lower.endsWith(QLatin1Char(' ') + r)) {
            out.append({QStringLiteral("name.role"), path, name, QStringLiteral("name repeats the control type '%1'").arg(r)});
            break;
        }
}

}  // namespace

void exposeLabelText(QWidget* w) {
    auto* l = qobject_cast<QLabel*>(w);
    if (!l || l->accessibleName().isEmpty() || !l->pixmap().isNull()) return;
    if (l->property("mgCappedName").toBool()) return;  // MG-2787: capLabelName keeps a short name for a long text
    if (l->accessibleDescription().isEmpty()) l->setAccessibleDescription(l->accessibleName());
    l->setAccessibleName(QString());
}

void capLabelName(QLabel* l, const QString& shortName) {
    if (!l) return;
    const bool longText = l->text().size() > 512;
    l->setProperty("mgCappedName", longText);
    if (longText) {
        l->setAccessibleName(shortName);
        l->setAccessibleDescription(l->text());
    } else {
        l->setAccessibleName(QString());
        l->setAccessibleDescription(shortName);
    }
}

void exposeLabelTextTree(QWidget* root) {
    if (!root) return;
    exposeLabelText(root);
    for (QLabel* l : root->findChildren<QLabel*>()) exposeLabelText(l);
}

QString spokenName(QWidget* w) {
    if (!w) return {};
#if defined(Q_OS_UNIX)
    // MAC-TEST-023 (fix round F5, 2026-12-07): on Q_OS_UNIX builds Qt's QAccessibleComboBox::text(Name) returns the
    // combo's current text even when an accessible name or a buddy label exists (Qt exposes the label through
    // relations there). Read what Windows' Name gives instead, QAccessibleWidget's rule: the accessibleName property,
    // else the buddy label's text, else the group box title, with the access-key '&' removed. A combo with neither
    // still reads empty here, so the scan keeps reporting it. Windows compiles none of this and is unchanged.
    if (auto* combo = qobject_cast<QComboBox*>(w)) {
        QString name = combo->accessibleName();
        if (name.isEmpty()) {
            if (QWidget* parent = combo->parentWidget()) {
                for (QObject* o : parent->children())
                    if (auto* l = qobject_cast<QLabel*>(o); l && l->buddy() == combo) { name = l->text(); break; }
                if (name.isEmpty())
                    if (auto* g = qobject_cast<QGroupBox*>(parent)) name = g->title();
            }
            static const QRegularExpression accessKey(QStringLiteral("&(.)"));
            name.replace(accessKey, QStringLiteral("\\1"));
        }
        return name.simplified();
    }
#endif
    QAccessibleInterface* i = QAccessible::queryAccessibleInterface(w);
    return i ? i->text(QAccessible::Name).simplified() : QString();
}

bool isActionable(QWidget* w) {
    if (!w || isInternal(w)) return false;
    if (qobject_cast<QAbstractButton*>(w) || qobject_cast<QComboBox*>(w) || qobject_cast<QLineEdit*>(w) || qobject_cast<QAbstractSpinBox*>(w) ||
        qobject_cast<QAbstractSlider*>(w) || qobject_cast<QPlainTextEdit*>(w) || qobject_cast<QTextEdit*>(w) || qobject_cast<QAbstractItemView*>(w) ||
        qobject_cast<QTabBar*>(w) || w->inherits("QKeySequenceEdit"))
        return true;
    if (auto* g = qobject_cast<QGroupBox*>(w); g && g->isCheckable()) return true;
    return QString::fromLatin1(w->metaObject()->className()).startsWith(QStringLiteral("mg::gui::")) && w->focusPolicy() != Qt::NoFocus;
}

QList<NamingDefect> namingDefects(QWidget* root) {
    QList<NamingDefect> out;
    if (!root) return out;
    QWidget* win = root->window();
    QList<QWidget*> widgets{root};
    for (QWidget* c : root->findChildren<QWidget*>())
        if (c->window() == win && c->isVisibleTo(win)) widgets.append(c);

    if (auto* dlg = qobject_cast<QDialog*>(win); dlg && (root == win)) {
        if (dlg->windowTitle().trimmed().isEmpty()) out.append({QStringLiteral("dialog.title"), pathOf(dlg), spokenName(dlg), QStringLiteral("dialog without a title")});
        if (spokenName(dlg).isEmpty()) out.append({QStringLiteral("dialog.name"), pathOf(dlg), QString(), QStringLiteral("dialog without a spoken name")});
    }

    QHash<QString, QList<QWidget*>> buttonsByName;  // owner + lower-case name
    for (QWidget* w : widgets) {
        if (auto* l = qobject_cast<QLabel*>(w)) {
            const QString text = plainText(l->text());
            const QString explicitName = l->accessibleName().simplified();
            // MG-2787: a label over 512 characters keeps a short name with its full text as the description
            // (capLabelName); the text is not hidden, it is read as the description.
            const bool cappedLong = l->property("mgCappedName").toBool() && plainText(l->accessibleDescription()) == text;
            if (!text.isEmpty() && !explicitName.isEmpty() && !explicitName.contains(text, Qt::CaseInsensitive) && !cappedLong)
                out.append({QStringLiteral("label.hidden"), pathOf(l), explicitName,
                            QStringLiteral("the fixed name hides the label text '%1'").arg(text.left(60))});
            continue;
        }
        if (!isActionable(w)) continue;
        const QString name = spokenName(w);
        if (auto* tb = qobject_cast<QTabBar*>(w)) {  // each tab is announced by its own text
            for (int i = 0; i < tb->count(); ++i) {
                QString t = tb->tabText(i);
                t.remove(QRegularExpression(QStringLiteral("&(?!&)")));
                if (t.trimmed().size() < 2 || !hasLetter(t))
                    out.append({QStringLiteral("name.weak"), pathOf(w), t, QStringLiteral("tab %1 has no usable text").arg(i)});
            }
            continue;
        }
        if (auto* v = qobject_cast<QAbstractItemView*>(w)) {
            if (name.isEmpty()) out.append({QStringLiteral("view.name"), pathOf(w), name, QStringLiteral("table or list without a name")});
            else checkName(w, name, QStringLiteral("name."), out);
            const bool tabular = qobject_cast<QTableView*>(v) || qobject_cast<QTreeView*>(v);
            if (tabular && v->model() && v->model()->columnCount() > 1) {
                for (int c = 0; c < v->model()->columnCount(); ++c) {
                    const bool hidden = qobject_cast<QTableView*>(v) ? static_cast<QTableView*>(v)->isColumnHidden(c)
                                                                     : static_cast<QTreeView*>(v)->isColumnHidden(c);
                    if (hidden) continue;
                    if (v->model()->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString().trimmed().isEmpty())
                        out.append({QStringLiteral("view.heading"), pathOf(w), name, QStringLiteral("column %1 has no heading").arg(c)});
                }
            }
            continue;
        }
        checkName(w, name, QStringLiteral("name."), out);
        const bool checkable = (qobject_cast<QAbstractButton*>(w) && static_cast<QAbstractButton*>(w)->isCheckable()) ||
                               (qobject_cast<QGroupBox*>(w) && static_cast<QGroupBox*>(w)->isCheckable());
        if (checkable) {
            QAccessibleInterface* i = QAccessible::queryAccessibleInterface(w);
            if (!i || !i->state().checkable)
                out.append({QStringLiteral("toggle.state"), pathOf(w), name, QStringLiteral("on/off state not exposed")});
        }
        // A tab bar's own scroll arrows are parts of that tab bar (the named control), as spin-box arrows are; several
        // dock tab groups each show their own pair once panels are small enough to overflow (MG-534).
        if (auto* b = qobject_cast<QAbstractButton*>(w); b && b->isEnabled() && !name.isEmpty() && !qobject_cast<QTabBar*>(b->parentWidget()))
            buttonsByName[ownerOf(b) + QLatin1Char('|') + name.toLower()].append(b);
    }
    for (auto it = buttonsByName.cbegin(); it != buttonsByName.cend(); ++it) {
        if (it.value().size() < 2) continue;
        QStringList paths;
        for (QWidget* b : it.value()) paths << pathOf(b);
        out.append({QStringLiteral("name.duplicate"), paths.join(QStringLiteral(" + ")), spokenName(it.value().front()),
                    QStringLiteral("%1 buttons share this name in one panel").arg(it.value().size())});
    }
    return out;
}

}  // namespace mg::gui
