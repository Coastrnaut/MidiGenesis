// MG-467..MG-471 agent visualization styling.
#include "agent_viz_style.h"

#include <QPalette>
#include <QVariant>
#include <QWidget>

#include "midigenesis/orchestration/agent_viz.h"

namespace mg::gui {

QString agentVizTheme(const QWidget* w) {
    for (const QWidget* p = w; p; p = p->parentWidget()) {
        const QVariant v = p->property("mgTheme");
        if (v.isValid() && !v.toString().isEmpty()) return v.toString();
    }
    if (!w) return QStringLiteral("light");
    // The studio applies the MG-312 token palettes: an exact window colour names the theme (high contrast included).
    const QColor window = w->palette().color(QPalette::Window);
    for (const char* theme : {"high-contrast", "dark", "light"})
        if (const auto hex = orch::vizThemeColor(theme, "window"); hex && QColor(QString::fromStdString(*hex)) == window)
            return QString::fromLatin1(theme);
    if (window.lightness() < 128) return QStringLiteral("dark");
    return QStringLiteral("light");
}

QColor agentVizColor(const QWidget* w, std::string_view token) {
    const auto hex = orch::vizThemeColor(agentVizTheme(w).toStdString(), token);
    if (hex) return QColor(QString::fromStdString(*hex));
    return w ? w->palette().color(QPalette::WindowText) : QColor(Qt::black);
}

QString agentVizCueText(std::string_view word) {
    const auto cue = orch::vizCue(word);
    return QString::fromUtf8(cue.symbol.data(), static_cast<qsizetype>(cue.symbol.size())) + QLatin1Char(' ') +
           QString::fromUtf8(word.data(), static_cast<qsizetype>(word.size()));
}

}  // namespace mg::gui
