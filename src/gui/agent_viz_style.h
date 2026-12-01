#pragma once
// MG-467..MG-471 agent visualization styling in the GUI: the theme a panel is shown in and the MG-312 status token
// colours of that theme (mg::orch::vizThemeColor). The theme is the "mgTheme" property of the nearest ancestor that has
// one ("light" | "dark" | "high-contrast"), else derived from the palette (dark window -> "dark"). Colour is never the
// only cue: callers always show the cue's word and symbol too.
#include <QColor>
#include <QString>
#include <string_view>

class QWidget;

namespace mg::gui {

QString agentVizTheme(const QWidget* w);
// The token colour in the widget's theme; the palette text colour when the token is unknown.
QColor agentVizColor(const QWidget* w, std::string_view token);
// "<symbol> <word>" of a status word (mg::orch::vizCue).
QString agentVizCueText(std::string_view word);

}  // namespace mg::gui
