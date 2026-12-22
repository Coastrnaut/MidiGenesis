// MG-536 follow-up: compact status-bar texts at large text sizes (see the header).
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
    QPointer<QStatusBar> bar_;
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

void setStatusBarSpokenTexts(QWidget* control, const QString& full, const QString& compact) {
    if (!control) return;
    control->setProperty(kSpoken, true);
    control->setProperty(kFull, full);
    control->setProperty(kCompact, compact.isEmpty() ? full : compact);
    applyTexts(control);
}

}  // namespace mg::gui
