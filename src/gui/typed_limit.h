#pragma once
// MG-4396: a limit that is typed counts when the typing is finished: Enter, Tab, or another field or button of the studio. Key by
// key, "0.25" would be 0 for a moment, and 0 means "no limit".
#include <QAbstractSpinBox>
#include <QApplication>
#include <QCoreApplication>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLocale>
#include <QObject>
#include <QSpinBox>
#include <QTimer>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace mg::gui {

// Another program, a message box or an opened list in front of the field does not finish the number; the typing goes on after it.
class TypingGoesOn : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject*, QEvent* e) override {
        if (e->type() != QEvent::FocusOut) return false;
        const auto why = static_cast<QFocusEvent*>(e)->reason();
        return why == Qt::ActiveWindowFocusReason || why == Qt::PopupFocusReason;
    }
};

// `box`: a QSpinBox or QDoubleSpinBox. Its valueChanged then comes once for a typed number, and at once for each step.
template <class Box>
void storeWhenTyped(Box* box) {
    box->setKeyboardTracking(false);
    box->installEventFilter(new TypingGoesOn(box));
}

// MG-4692: a "0 = no limit" field takes only a finished number when the typing ends. "0." (on the way to "0.25"), "", "-" and the
// like are never turned into a value: the field shows the stored value again, the page shows N1, and the keyboard stays there.
// Only the plain text "0" means no limit. The text the field itself shows for the stored value ("0.0000") is not a typed text.
// Returns the number, or nothing for an unfinished text. `decimals` 0: digits only.
inline std::optional<double> finishedLimit(const QString& typed, int decimals, double max, QChar point) {
    const QString text = typed.trimmed();
    if (text.isEmpty()) return std::nullopt;
    int i = 0;
    while (i < text.size() && text[i].isDigit() && text[i].unicode() < 128) ++i;
    if (i == 0) return std::nullopt;  // a sign, a point or a letter first
    QString plain = text.left(i);
    if (i < text.size()) {
        if (decimals <= 0 || text[i] != point) return std::nullopt;
        const QString fraction = text.mid(i + 1);
        if (fraction.isEmpty() || fraction.size() > decimals) return std::nullopt;  // "0." or more decimals than the field shows
        for (const QChar c : fraction)
            if (!c.isDigit() || c.unicode() >= 128) return std::nullopt;
        plain += QLatin1Char('.') + fraction;
    }
    bool ok = false;
    const double value = plain.toDouble(&ok);
    if (!ok || value > max) return std::nullopt;  // above the range: refused, never clamped
    if (value == 0 && text != QLatin1String("0")) return std::nullopt;  // "00", "0.0": only "0" means no limit
    return value;
}

// N1 (owner wording, MG-4692 spec "Owner texts"; draft awaiting the owner's yes).
inline QString notTakenNotice(const QString& typed, const QString& label, const QString& stays) {
    return QCoreApplication::translate("mg::gui::NoLimitField", "Not taken: \"%1\" is not a finished number for %2. The limit stays %3. Type 0 for no limit.")
        .arg(typed, label, stays);
}

// The guard of one field. `report(box, text)`: the page shows `text` for the field (empty: the field's line goes away).
class NoLimitField : public QObject {
public:
    using Report = std::function<void(QAbstractSpinBox*, const QString&)>;
    NoLimitField(QAbstractSpinBox* box, QString label, Report report) : QObject(box), box_(box), label_(std::move(label)), report_(std::move(report)) {
        setObjectName(QStringLiteral("mgNoLimitField"));
        box->installEventFilter(this);
    }
    std::vector<std::function<void()>> onRefused;  // MG-4318's "typed again" forgets the refused text

    // The text the field shows for its stored value (QSpinBox::textFromValue / QDoubleSpinBox::textFromValue without a group separator).
    QString display() const {
        const QLocale l = box_->locale();
        QString s;
        if (const auto* d = qobject_cast<const QDoubleSpinBox*>(box_)) s = l.toString(d->value(), 'f', d->decimals());
        else if (const auto* n = qobject_cast<const QSpinBox*>(box_)) s = l.toString(n->value());
        if (!box_->isGroupSeparatorShown()) s.remove(l.groupSeparator());
        return s;
    }
    QString shortNumber() const {  // 5.0000 is said as 5, 0.2500 as 0.25
        QString s = display();
        const QString point = box_->locale().decimalPoint();
        if (!s.contains(point)) return s;
        while (s.endsWith(QLatin1Char('0'))) s.chop(1);
        if (s.endsWith(point)) s.chop(point.size());
        return s;
    }
    double stored() const {
        if (const auto* d = qobject_cast<const QDoubleSpinBox*>(box_)) return d->value();
        if (const auto* n = qobject_cast<const QSpinBox*>(box_)) return n->value();
        return 0;
    }
    QString text() const { return box_->findChild<QLineEdit*>() ? box_->findChild<QLineEdit*>()->text() : QString(); }
    bool untouched() const { return text().trimmed() == display(); }
    bool finished() const {
        const auto* d = qobject_cast<const QDoubleSpinBox*>(box_);
        const auto* n = qobject_cast<const QSpinBox*>(box_);
        const double max = d ? d->maximum() : n ? n->maximum() : 0;
        return finishedLimit(text(), d ? d->decimals() : 0, max, box_->locale().decimalPoint().at(0)).has_value();
    }
    bool unfinished() const { return !untouched() && !finished(); }

    // At the end of the typing: an unfinished text is put back to the stored value and named. True when it was refused.
    bool refuse(bool keepFocus = true) {
        if (!unfinished()) return false;
        const QString typed = text();
        restore();
        report_(box_, notTakenNotice(typed, label_, stored() == 0 ? QCoreApplication::translate("mg::gui::NoLimitField", "no limit") : shortNumber()));
        if (keepFocus) QTimer::singleShot(0, box_, [b = box_] { b->setFocus(Qt::OtherFocusReason); });
        return true;
    }
    // A button that took the keyboard from the field refused its text just before its click: the click does not go ahead either.
    bool takeClickRefusal() { return std::exchange(clickRefused_, false); }

protected:
    bool eventFilter(QObject* watched, QEvent* e) override {
        if (clickRefused_ && e->type() == QEvent::MouseButtonRelease)  // the click that took the keyboard ends after its own slot
            QTimer::singleShot(0, this, [this] {
                clickRefused_ = false;
                qApp->removeEventFilter(this);
            });
        if (watched != box_) return false;
        switch (e->type()) {
        case QEvent::KeyPress: {
            const int key = static_cast<QKeyEvent*>(e)->key();
            if (key == Qt::Key_Return || key == Qt::Key_Enter) {
                if (refuse()) return true;
                if (!untouched()) report_(box_, {});  // a finished number is stored now
                return false;
            }
            if ((key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_PageUp || key == Qt::Key_PageDown) && unfinished()) restore();
            return false;
        }
        case QEvent::Wheel:
            if (unfinished()) restore();  // a step starts from the stored value
            return false;
        case QEvent::FocusOut: {
            const auto why = static_cast<QFocusEvent*>(e)->reason();
            if (why == Qt::ActiveWindowFocusReason || why == Qt::PopupFocusReason) return false;  // MG-4396: the typing goes on
            if (!refuse()) {
                if (!untouched()) report_(box_, {});  // a finished number is stored now
                return false;
            }
            if (why == Qt::MouseFocusReason && !clickRefused_) {
                clickRefused_ = true;
                qApp->installEventFilter(this);
            }
            return true;  // the typing did not end with a number: nothing is interpreted or reported as finished
        }
        case QEvent::Hide:
            if (unfinished()) restore();  // the page or window closes: nothing stored, nothing asked
            return false;
        default:
            return false;
        }
    }

private:
    void restore() {
        if (auto* edit = box_->findChild<QLineEdit*>()) edit->setText(display());
        for (const auto& f : onRefused) f();
    }
    QAbstractSpinBox* box_;
    QString label_;
    Report report_;
    bool clickRefused_ = false;
};

// MG-4396 plus MG-4692 for a field where 0 means "no limit". Call before onTypedAgain and before connecting valueChanged.
template <class Box>
NoLimitField* storeWhenTypedNoLimit(Box* box, const QString& label, NoLimitField::Report report) {
    storeWhenTyped(box);
    auto* guard = new NoLimitField(box, label, report);  // installed after TypingGoesOn, so it sees the events first
    QObject::connect(box, &Box::valueChanged, guard, [box, report] { report(box, {}); });  // a stored value clears N1
    return guard;
}

}  // namespace mg::gui
