#include "motion_prefs.h"

#include <QAbstractAnimation>
#include <QApplication>
#include <QLabel>
#include <QMainWindow>
#include <QMovie>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QSettings>
#include <memory>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "midigenesis/timeline/navigation.h"
#include "pianoroll_raster.h"

namespace mg::gui {

namespace {
std::optional<bool> g_systemOverride;

std::unique_ptr<QSettings> openSettings(const QString& file) {
    return std::unique_ptr<QSettings>(file.isEmpty() ? new QSettings() : new QSettings(file, QSettings::IniFormat));
}

const char* effectName(Qt::UIEffect e) {
    switch (e) {
        case Qt::UI_AnimateMenu: return "animated menus";
        case Qt::UI_FadeMenu: return "fading menus";
        case Qt::UI_AnimateCombo: return "animated combo boxes";
        case Qt::UI_AnimateTooltip: return "animated tooltips";
        case Qt::UI_FadeTooltip: return "fading tooltips";
        case Qt::UI_AnimateToolBox: return "animated tool boxes";
        default: return "other effect";
    }
}
}  // namespace

bool systemAnimationsEnabled() {
    if (g_systemOverride) return *g_systemOverride;
#ifdef Q_OS_WIN
    BOOL on = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &on, 0)) return on != FALSE;
#endif
    return true;
}

void setSystemAnimationsForTest(std::optional<bool> value) { g_systemOverride = value; }

void applyMotion(QMainWindow* window, bool reduce) {
    // UI_General gates every other effect (isEffectEnabled is false for all of them while it is off).
    QApplication::setEffectEnabled(Qt::UI_General, !reduce);
    for (Qt::UIEffect e : kMotionEffects) QApplication::setEffectEnabled(e, !reduce);
    if (window) window->setAnimated(!reduce);
}

QStringList enabledMotionEffects() {
    QStringList on;
    for (Qt::UIEffect e : kMotionEffects)
        if (QApplication::isEffectEnabled(e)) on << QString::fromLatin1(effectName(e));
    return on;
}

bool MotionPreferences::reduceMotion() const {
    auto s = openSettings(file_);
    const QString key = QStringLiteral("ui/reducedMotion");
    return s->contains(key) ? s->value(key).toBool() : !systemAnimationsEnabled();
}

void MotionPreferences::setReduceMotion(bool on) const {
    auto s = openSettings(file_);
    s->setValue(QStringLiteral("ui/reducedMotion"), on);
    s->sync();
}

bool MotionPreferences::followPlayhead() const {
    return openSettings(file_)->value(QStringLiteral("ui/followPlayhead"), true).toBool();
}

void MotionPreferences::setFollowPlayhead(bool on) const {
    auto s = openSettings(file_);
    s->setValue(QStringLiteral("ui/followPlayhead"), on);
    s->sync();
}

void applyFollow(QWidget* root, mg::tl::SharedPlayhead* shared, bool on) {
    if (shared) (void)shared->setFollow(on);
    if (!root) return;
    for (auto* roll : root->findChildren<LayeredRollWidget*>()) roll->followController().setEnabled(on);
}

QStringList animationFindings(QWidget* root) {
    QStringList out;
    const auto name = [](const QObject* o) {
        return o->objectName().isEmpty() ? QString::fromLatin1(o->metaObject()->className()) : o->objectName();
    };
    // Stopped animation objects are inert (for example the dock layout's geometry animators, which only run while the
    // window is animated, see applyMotion); a running or paused one is motion on screen.
    for (auto* a : root->findChildren<QAbstractAnimation*>())
        if (a->state() != QAbstractAnimation::Stopped)
        out << QStringLiteral("%1: running animation (parent %2, target %3)")
                   .arg(name(a), a->parent() ? name(a->parent()) : QString(),
                        qobject_cast<QPropertyAnimation*>(a) && qobject_cast<QPropertyAnimation*>(a)->targetObject()
                            ? QString::fromLatin1(qobject_cast<QPropertyAnimation*>(a)->targetObject()->metaObject()->className()) + QLatin1Char('/') +
                                  QString::fromLatin1(qobject_cast<QPropertyAnimation*>(a)->propertyName())
                            : QString());
    for (auto* p : root->findChildren<QProgressBar*>())
        if (p->minimum() == 0 && p->maximum() == 0) out << QStringLiteral("%1: indeterminate busy indicator").arg(name(p));
    for (auto* l : root->findChildren<QLabel*>())
        if (l->movie()) out << QStringLiteral("%1: animated image").arg(name(l));
    for (auto* m : root->findChildren<QMovie*>()) out << QStringLiteral("%1: animated image").arg(name(m));
    return out;
}

}  // namespace mg::gui
