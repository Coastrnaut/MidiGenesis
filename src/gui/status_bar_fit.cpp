// MG-536 follow-up: compact status-bar texts at large text sizes (see the header). MG-5287: a fit whose inputs are as
// when the last fit ended changes nothing, so the bar settles.
#include "status_bar_fit.h"

#include <QAbstractButton>
#include <QEvent>
#include <QLabel>
#include <QPointer>
#include <QSizeGrip>
#include <QStatusBar>
#include <QTimer>
#include <algorithm>

namespace mg::gui {

namespace {

constexpr const char* kFull = "mgStatusFullText";
constexpr const char* kCompact = "mgStatusCompactText";
constexpr const char* kBarCompact = "mgStatusBarCompact";
constexpr const char* kSpoken = "mgStatusSpokenText";
constexpr const char* kRank = "mgStatusCompactRank";
constexpr const char* kShownCompact = "mgStatusShownCompact";

QString shownText(const QWidget* w) {
    if (auto* l = qobject_cast<const QLabel*>(w)) return l->text();
    if (auto* b = qobject_cast<const QAbstractButton*>(w)) return b->text();
    return {};
}

void showText(QWidget* w, bool compact) {
    w->setProperty(kShownCompact, compact);
    const QString text = w->property(compact ? kCompact : kFull).toString();
    if (auto* l = qobject_cast<QLabel*>(w)) l->setText(text);
    else if (auto* b = qobject_cast<QAbstractButton*>(w)) b->setText(text);
    if (w->property(kSpoken).toBool()) {
        const QString name = compact && text != w->property(kFull).toString() ? w->property(kFull).toString() : QString();
        if (w->accessibleName() != name) w->setAccessibleName(name);
    }
}

class StatusBarFit final : public QObject {
public:
    explicit StatusBarFit(QStatusBar* bar) : QObject(bar), bar_(bar) {
        setObjectName(QStringLiteral("statusBarFit"));
        bar->installEventFilter(this);
    }
    void schedule() {
        if (pending_) return;
        pending_ = true;
        QTimer::singleShot(0, this, [this] {
            pending_ = false;
            fit();
        });
    }
    void fit() {
        if (!bar_) return;
        // MG-5287: the fit's own text changes ask the bar for a layout, and a layout asks for a fit. That fit sees what
        // the last one left and stops here; any change from outside makes the key differ.
        if (key() == last_) return;
        QList<QWidget*> controls;
        for (QWidget* w : bar_->findChildren<QWidget*>())
            if (w->property(kFull).isValid()) controls << w;
        for (QWidget* w : controls) showText(w, false);
        auto need = [this] {
            int n = 0;
            for (QObject* o : bar_->children()) {
                auto* w = qobject_cast<QWidget*>(o);
                if (!w || qobject_cast<QSizeGrip*>(w) || !w->isVisibleTo(bar_) || w->isWindow()) continue;
                n += std::max(w->sizeHint().width(), w->minimumSizeHint().width()) + 6;  // + the bar's item spacing
            }
            return n;
        };
        // One control at a time, lowest rank first (then in creation order), until the bar fits: a crowded bar keeps
        // the full texts of the controls compacted last (the AI activity summary) as long as it can.
        std::stable_sort(controls.begin(), controls.end(),
                         [](QWidget* a, QWidget* b) { return a->property(kRank).toInt() < b->property(kRank).toInt(); });
        bool compact = false;
        const int room = bar_->contentsRect().width();
        for (QWidget* w : controls) {
            if (need() <= room) break;
            showText(w, true);
            compact = true;
        }
        bar_->setProperty(kBarCompact, compact);
        last_ = key();
    }

protected:
    bool eventFilter(QObject* o, QEvent* e) override {
        if (o == bar_) {
            switch (e->type()) {
                case QEvent::Resize:
                case QEvent::Show:
                case QEvent::FontChange:
                case QEvent::LayoutRequest:
                case QEvent::ChildAdded:
                    schedule();
                    break;
                default:
                    break;
            }
        }
        return QObject::eventFilter(o, e);
    }

private:
    // Everything the fit's result depends on (specs/5287-mg-5287-status-bar-settles/data-model.md): the room; each counted
    // widget's visibility and sizes; each control's texts, rank, font and what it shows.
    QString key() const {
        QString k = QString::number(bar_->contentsRect().width());
        for (QObject* o : bar_->children()) {
            auto* w = qobject_cast<QWidget*>(o);
            if (!w || qobject_cast<QSizeGrip*>(w) || w->isWindow()) continue;
            const bool counted = w->isVisibleTo(bar_);
            k += QStringLiteral("|w%1:%2").arg(quintptr(w), 0, 16).arg(int(counted));
            if (counted) k += QStringLiteral(":%1:%2").arg(w->sizeHint().width()).arg(w->minimumSizeHint().width());
        }
        for (QWidget* w : bar_->findChildren<QWidget*>()) {
            if (!w->property(kFull).isValid()) continue;
            k += QStringLiteral("|c%1:%2:%3").arg(quintptr(w), 0, 16).arg(w->property(kRank).toInt()).arg(int(w->property(kShownCompact).toBool()));
            for (const QString& s : {w->property(kFull).toString(), w->property(kCompact).toString(), shownText(w)}) k += QChar(0x1f) + s;
            k += QChar(0x1f) + w->font().key();  // the hidden text's width changes with the font too
        }
        return k;
    }

    QPointer<QStatusBar> bar_;
    QString last_;  // the key when the last fit ended; empty until the first fit
    bool pending_ = false;
};

StatusBarFit* fitOf(QStatusBar* bar) {
    return static_cast<StatusBarFit*>(bar->findChild<QObject*>(QStringLiteral("statusBarFit"), Qt::FindDirectChildrenOnly));
}

QStatusBar* barOf(QWidget* w) {
    for (QWidget* p = w; p; p = p->parentWidget())
        if (auto* b = qobject_cast<QStatusBar*>(p)) return b;
    return nullptr;
}

}  // namespace

void installStatusBarFit(QStatusBar* bar) {
    if (!bar || fitOf(bar)) return;
    (new StatusBarFit(bar))->schedule();
}

bool statusBarCompact(const QStatusBar* bar) { return bar && bar->property(kBarCompact).toBool(); }

namespace {
void applyTexts(QWidget* control) {
    QStatusBar* bar = barOf(control);
    showText(control, control->property(kShownCompact).toBool());
    if (bar) {
        installStatusBarFit(bar);
        if (auto* fit = fitOf(bar)) fit->schedule();
    }
}
}  // namespace

void setStatusBarTexts(QWidget* control, const QString& full, const QString& compact) {
    if (!control) return;
    control->setProperty(kFull, full);
    control->setProperty(kCompact, compact.isEmpty() ? full : compact);
    control->setToolTip(full);
    control->setAccessibleDescription(full);
    applyTexts(control);
}

void setStatusBarCompactRank(QWidget* control, int rank) {
    if (control) control->setProperty(kRank, rank);
}

void setStatusBarStepsAside(QWidget*, int) {}
bool statusBarAside(const QWidget*) { return false; }
void setStatusBarNoticeTime(QStatusBar*, int) {}

void setStatusBarSpokenTexts(QWidget* control, const QString& full, const QString& compact) {
    if (!control) return;
    control->setProperty(kSpoken, true);
    control->setProperty(kFull, full);
    control->setProperty(kCompact, compact.isEmpty() ? full : compact);
    applyTexts(control);
}

}  // namespace mg::gui
