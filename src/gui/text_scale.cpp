#include "text_scale.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QFontMetrics>
#include <QLabel>
#include <QMenu>
#include <QPlainTextEdit>
#include <QSettings>
#include <QStatusBar>
#include <QTextDocument>
#include <QTextEdit>
#include <algorithm>
#include <memory>

namespace mg::gui {

namespace {
constexpr int kSteps[] = {100, 125, 150, 175, 200, 225};
static_assert(kSteps[0] == kMinTextScale && kSteps[5] == kMaxTextScale, "menu steps span the Windows range");

std::unique_ptr<QSettings> openSettings(const QString& file) {
    return std::unique_ptr<QSettings>(file.isEmpty() ? new QSettings() : new QSettings(file, QSettings::IniFormat));
}
}  // namespace

int clampTextScale(int percent) {
    if (percent == kTextScaleFollowSystem) return percent;
    return std::clamp(percent, kMinTextScale, kMaxTextScale);
}

int systemTextScalePercent() {
#ifdef Q_OS_WIN
    QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Accessibility"), QSettings::NativeFormat);
    bool ok = false;
    const int v = reg.value(QStringLiteral("TextScaleFactor"), 100).toInt(&ok);
    if (ok && v >= kMinTextScale && v <= kMaxTextScale) return v;
#endif
    return 100;
}

TextScaleController::TextScaleController(const QString& settingsFile, QObject* parent)
    : QObject(parent), settingsFile_(settingsFile), base_(QApplication::font()) {}

TextScaleController::~TextScaleController() { QApplication::setFont(base_); }

int TextScaleController::effectivePercent() const {
    if (preference_ != kTextScaleFollowSystem) return preference_;
    return systemOverride_ >= 0 ? systemOverride_ : systemTextScalePercent();
}

void TextScaleController::setSystemPercentForTest(int percent) {
    systemOverride_ = std::clamp(percent, kMinTextScale, kMaxTextScale);
    apply();
}

void TextScaleController::setPreference(int percent) {
    preference_ = clampTextScale(percent);
    auto s = openSettings(settingsFile_);
    s->setValue(QStringLiteral("ui/textScale"), preference_);  // stored at once (no Save layout needed)
    s->sync();
    apply();
}

void TextScaleController::load() {
    auto s = openSettings(settingsFile_);
    preference_ = clampTextScale(s->value(QStringLiteral("ui/textScale"), kTextScaleFollowSystem).toInt());
    apply();
}

void TextScaleController::apply() {
    const int p = effectivePercent();
    QFont f = base_;
    if (base_.pointSizeF() > 0) f.setPointSizeF(base_.pointSizeF() * p / 100.0);
    else if (base_.pixelSize() > 0) f.setPixelSize(std::max(1, base_.pixelSize() * p / 100));
    QApplication::setFont(f);  // reaches every widget without its own font; layouts reflow from size hints
    syncMenu();
    emit changed(p);
}

QMenu* TextScaleController::buildMenu(QWidget* parent) {
    auto* menu = new QMenu(tr("Text si&ze"), parent);
    menu->setObjectName(QStringLiteral("menuTextSize"));
    group_ = new QActionGroup(menu);
    group_->setExclusive(true);
    followAction_ = menu->addAction(QString());
    followAction_->setObjectName(QStringLiteral("actionTextSizeFollowSystem"));
    followAction_->setCheckable(true);
    followAction_->setData(kTextScaleFollowSystem);
    group_->addAction(followAction_);
    menu->addSeparator();
    const auto addStep = [&](int index) {
        auto* a = menu->addAction(QStringLiteral("&%1  %2 %").arg(index + 1).arg(kSteps[index]));
        a->setCheckable(true);
        a->setData(kSteps[index]);
        group_->addAction(a);
        return a;
    };
    // Literal object names, so the source inventory (MG-302) and the capability map find them.
    addStep(0)->setObjectName(QStringLiteral("actionTextSize100"));
    addStep(1)->setObjectName(QStringLiteral("actionTextSize125"));
    addStep(2)->setObjectName(QStringLiteral("actionTextSize150"));
    addStep(3)->setObjectName(QStringLiteral("actionTextSize175"));
    addStep(4)->setObjectName(QStringLiteral("actionTextSize200"));
    addStep(5)->setObjectName(QStringLiteral("actionTextSize225"));
    connect(group_, &QActionGroup::triggered, this, [this](QAction* a) { setPreference(a->data().toInt()); });
    syncMenu();
    return menu;
}

void TextScaleController::syncMenu() {
    if (!group_) return;
    const int sys = systemOverride_ >= 0 ? systemOverride_ : systemTextScalePercent();
    followAction_->setText(tr("&Follow Windows text size (%1 %)").arg(sys));
    for (QAction* a : group_->actions()) a->setChecked(a->data().toInt() == preference_);
}

namespace {
class MinimumLines : public QObject {
public:
    MinimumLines(QPlainTextEdit* edit, int lines) : QObject(edit), edit_(edit), lines_(lines) { update(); }
    bool eventFilter(QObject* o, QEvent* e) override {
        if (o == edit_ && e->type() == QEvent::FontChange) update();
        return false;
    }
    void update() {
        const int margins = int(2 * edit_->document()->documentMargin()) + 2 * edit_->frameWidth();
        edit_->setMinimumHeight(lines_ * QFontMetrics(edit_->font()).lineSpacing() + margins);
    }

private:
    QPlainTextEdit* edit_;
    int lines_;
};
}  // namespace

void keepMinimumLines(QPlainTextEdit* edit, int lines) {
    if (!edit) return;
    edit->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    edit->installEventFilter(new MinimumLines(edit, lines));
}

void mirrorStatusMessage(QStatusBar* bar) {
    if (!bar) return;
    const auto mirror = [bar](const QString& m) {
        bar->setToolTip(m);
        bar->setAccessibleDescription(m);
    };
    mirror(bar->currentMessage());
    QObject::connect(bar, &QStatusBar::messageChanged, bar, mirror);
}

QStringList clippedText(QWidget* root) {
    QStringList out;
    const auto name = [](const QWidget* w) {
        return w->objectName().isEmpty() ? QString::fromLatin1(w->metaObject()->className()) : w->objectName();
    };
    for (QWidget* w : root->findChildren<QWidget*>()) {
        if (!w->isVisibleTo(root)) continue;
        if (auto* l = qobject_cast<QLabel*>(w)) {
            if (l->text().isEmpty() || l->textFormat() == Qt::RichText || !l->pixmap().isNull()) continue;
            const QRect cr = l->contentsRect();
            const QFontMetrics fm(l->font());
            if (l->wordWrap()) {
                const int need = l->heightForWidth(l->width());
                if (need > l->height()) out << QStringLiteral("%1: wrapped text needs %2 px, has %3").arg(name(l)).arg(need).arg(l->height());
            } else {
                int widest = 0;
                for (const QString& line : l->text().split(QLatin1Char('\n'))) widest = std::max(widest, fm.horizontalAdvance(line));
                if (widest > cr.width()) out << QStringLiteral("%1: text needs %2 px, has %3").arg(name(l)).arg(widest).arg(cr.width());
                if (fm.height() > cr.height()) out << QStringLiteral("%1: line needs %2 px high, has %3").arg(name(l)).arg(fm.height()).arg(cr.height());
            }
        } else if (auto* e = qobject_cast<QPlainTextEdit*>(w)) {
            const int line = QFontMetrics(e->font()).lineSpacing();
            if (e->viewport()->height() < line) out << QStringLiteral("%1: less than one line visible").arg(name(e));
        } else if (auto* t = qobject_cast<QTextEdit*>(w)) {
            const int line = QFontMetrics(t->font()).lineSpacing();
            if (t->viewport()->height() < line) out << QStringLiteral("%1: less than one line visible").arg(name(t));
        }
    }
    return out;
}

}  // namespace mg::gui
