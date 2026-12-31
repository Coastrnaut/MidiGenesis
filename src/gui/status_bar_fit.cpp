// MG-536 follow-up: compact status-bar texts at large text sizes (see the header). MG-5287: a fit whose inputs are as
// when the last fit ended changes nothing, so the bar settles. MG-5359: room for the notice; labels step aside for it.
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
constexpr const char* kStepsAside = "mgStatusStepsAsideRank";
constexpr const char* kAside = "mgStatusAside";
constexpr int kSpacing = 6;        // Qt's room after each field
constexpr int kNoticeMargins = 8;  // Qt paints the message from 6 px at the left to 2 px before the first field
constexpr int kNoticeTimeMs = 10000;

// A label takes part only while it has a rank of 0 or more.
bool stepsAside(const QWidget* w) {
    const QVariant rank = w->property(kStepsAside);
    return rank.isValid() && rank.toInt() >= 0;
}

// Width 0, not hidden: Tab and screen readers still reach it, and whether it is hidden stays its owner's choice.
void setAside(QWidget* w, bool aside) {
    if (w->property(kAside).toBool() == aside) return;
    w->setProperty(kAside, aside);
    w->setMaximumWidth(aside ? 0 : QWIDGETSIZE_MAX);
}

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
        noticeTimer_.setSingleShot(true);
        noticeTimer_.setInterval(kNoticeTimeMs);
        connect(&noticeTimer_, &QTimer::timeout, this, [this] {
            timeUp_ = true;
            schedule();
        });
        connect(bar, &QStatusBar::messageChanged, this, [this](const QString& notice) { noticeShown(notice); });
        noticeShown(bar->currentMessage());
    }
    void setNoticeTime(int ms) { noticeTimer_.setInterval(ms); }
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
        QList<QWidget*> aside;
        auto need = [this, &aside] {
            int n = 0;
            for (QObject* o : bar_->children()) {
                auto* w = qobject_cast<QWidget*>(o);
                if (!w || qobject_cast<QSizeGrip*>(w) || !w->isVisibleTo(bar_) || w->isWindow()) continue;
                n += (aside.contains(w) ? 0 : std::max(w->sizeHint().width(), w->minimumSizeHint().width())) + kSpacing;
            }
            return n;
        };
        // One control at a time, lowest rank first (then in creation order), until the bar fits: a crowded bar keeps
        // the full texts of the controls compacted last (the AI activity summary) as long as it can.
        std::stable_sort(controls.begin(), controls.end(),
                         [](QWidget* a, QWidget* b) { return a->property(kRank).toInt() < b->property(kRank).toInt(); });
        bool compact = false;
        const int room = bar_->contentsRect().width() - noticeRoom();
        for (QWidget* w : controls) {
            if (need() <= room) break;
            showText(w, true);
            compact = true;
        }
        // Still too narrow for the notice: labels step aside, lowest rank first.
        QList<QWidget*> labels = asideLabels();
        std::stable_sort(labels.begin(), labels.end(),
                         [](QWidget* a, QWidget* b) { return a->property(kStepsAside).toInt() < b->property(kStepsAside).toInt(); });
        for (QWidget* w : labels) {
            if (bar_->currentMessage().isEmpty() || timeUp_ || need() <= room) break;
            if (stepsAside(w) && w->isVisibleTo(bar_) && !w->hasFocus()) aside << w;
        }
        for (QWidget* w : labels) {
            setAside(w, aside.contains(w));
            w->installEventFilter(this);  // for its focus; Qt keeps one filter however often it is asked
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
        } else if (e->type() == QEvent::FocusIn || e->type() == QEvent::FocusOut) {
            schedule();
        }
        return QObject::eventFilter(o, e);
    }

private:
    void noticeShown(const QString& notice) {
        timeUp_ = false;
        if (notice.isEmpty()) noticeTimer_.stop();
        else noticeTimer_.start();
        schedule();
    }
    // What a notice takes from the fields: its text, at most half of the bar, and the size grip. 0 without a notice.
    int noticeRoom() const {
        if (bar_->currentMessage().isEmpty()) return 0;
        int n = std::min(bar_->fontMetrics().horizontalAdvance(bar_->currentMessage()) + kNoticeMargins, bar_->contentsRect().width() / 2);
        const auto* grip = bar_->findChild<QSizeGrip*>(QString(), Qt::FindDirectChildrenOnly);
        if (grip && grip->isVisibleTo(bar_)) n += grip->sizeHint().width() + kSpacing;
        return n;
    }
    // Every label that takes part or took part.
    QList<QWidget*> asideLabels() const {
        QList<QWidget*> out;
        for (QWidget* w : bar_->findChildren<QWidget*>())
            if (w->property(kStepsAside).isValid()) out << w;
        return out;
    }
    // Everything the fit's result depends on (specs/5287-mg-5287-status-bar-settles/data-model.md): the room; each counted
    // widget's visibility and sizes; each control's texts, rank, font and what it shows; the notice's room and whether its time is up;
    // each label that can step aside, with its rank, its focus and whether it is aside (MG-5359).
    QString key() const {
        QString k = QStringLiteral("%1:%2:%3").arg(bar_->contentsRect().width()).arg(noticeRoom()).arg(int(timeUp_));
        for (QWidget* w : asideLabels())
            k += QStringLiteral("|a%1:%2:%3:%4").arg(quintptr(w), 0, 16).arg(w->property(kStepsAside).toInt()).arg(int(w->hasFocus())).arg(int(w->property(kAside).toBool()));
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
    QTimer noticeTimer_;    // how long labels may be aside for the present notice
    bool timeUp_ = false;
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

void setStatusBarStepsAside(QWidget* control, int rank) {
    if (!control) return;
    control->setProperty(kStepsAside, rank);
    QStatusBar* bar = barOf(control);
    if (!bar) return;
    installStatusBarFit(bar);
    fitOf(bar)->schedule();
}

bool statusBarAside(const QWidget* control) { return control && control->property(kAside).toBool(); }

void setStatusBarNoticeTime(QStatusBar* bar, int ms) {
    installStatusBarFit(bar);
    if (bar) fitOf(bar)->setNoticeTime(ms);
}

void setStatusBarSpokenTexts(QWidget* control, const QString& full, const QString& compact) {
    if (!control) return;
    control->setProperty(kSpoken, true);
    control->setProperty(kFull, full);
    control->setProperty(kCompact, compact.isEmpty() ? full : compact);
    applyTexts(control);
}

}  // namespace mg::gui
