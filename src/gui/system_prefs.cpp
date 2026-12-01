#include "system_prefs.h"

#include <QSettings>
#include <QString>
#include <QtGlobal>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mg::gui {

namespace {
std::optional<SystemPrefsMode> g_mode;
}  // namespace

SystemPrefsMode systemPrefsMode() {
    if (g_mode) return *g_mode;
    const QString env = qEnvironmentVariable(kSystemPrefsEnv).trimmed().toLower();
    return env == QStringLiteral("neutral") ? SystemPrefsMode::Neutral : SystemPrefsMode::Follow;
}

void setSystemPrefsModeForTest(std::optional<SystemPrefsMode> mode) { g_mode = mode; }

int resolveTextScale(SystemPrefsMode mode, int hostPercent) { return mode == SystemPrefsMode::Neutral ? kNeutralTextScale : hostPercent; }

bool resolveAnimations(SystemPrefsMode mode, bool hostAnimations) {
    return mode == SystemPrefsMode::Neutral ? kNeutralAnimations : hostAnimations;
}

int hostTextScalePercent() {
#ifdef Q_OS_WIN
    QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Accessibility"), QSettings::NativeFormat);
    bool ok = false;
    const int v = reg.value(QStringLiteral("TextScaleFactor"), 100).toInt(&ok);
    if (ok && v >= 100 && v <= 225) return v;
#endif
    return 100;
}

bool hostAnimationsEnabled() {
#ifdef Q_OS_WIN
    BOOL on = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &on, 0)) return on != FALSE;
#endif
    return true;
}

}  // namespace mg::gui
