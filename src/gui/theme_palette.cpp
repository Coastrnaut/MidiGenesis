// MG-533 studio theme palette and contrast audit. See theme_palette.h.
#include "theme_palette.h"

#include <QApplication>
#include <QColor>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

#include "midigenesis/core/json.h"
#include "midigenesis/pianoroll/palette.h"

namespace mg::gui {

namespace {

const Json& tokens() {
    static const Json t = [] {
        auto r = Json::parse(roll::TrackPalette::embeddedTokens());
        return r.ok() ? r.value() : Json::object();
    }();
    return t;
}

QString themeKey(const QString& theme) { return theme == "dark" || theme == "high-contrast" ? theme : QStringLiteral("light"); }

QColor token(const QString& theme, const char* name) {
    const Json& colors = tokens()["themes"][themeKey(theme).toStdString()]["colors"];
    const QColor c(QString::fromStdString(colors[name].asString()));
    return c.isValid() ? c : QColor(255, 0, 255);  // a broken token file shows up in the audit, never silently
}

roll::Rgba rgba(const QColor& c) { return {std::uint8_t(c.red()), std::uint8_t(c.green()), std::uint8_t(c.blue()), 255}; }
QColor qcolor(roll::Rgba c) { return QColor(c.r, c.g, c.b); }
roll::Theme rollTheme(const QString& theme) {
    return theme == "dark" ? roll::Theme::Dark : theme == "high-contrast" ? roll::Theme::HighContrast : roll::Theme::Light;
}

}  // namespace

QPalette tokenPalette(const QString& name) {
    const QString theme = themeKey(name);
    auto t = [&](const char* n) { return token(theme, n); };
    QPalette p;
    // The token file's Qt role table (tokens.json "qt").
    p.setColor(QPalette::Window, t("window"));
    p.setColor(QPalette::WindowText, t("text"));
    p.setColor(QPalette::Base, t("base"));
    p.setColor(QPalette::AlternateBase, t("window"));
    p.setColor(QPalette::Text, t("text"));
    p.setColor(QPalette::Button, t("surface"));
    p.setColor(QPalette::ButtonText, t("text"));
    p.setColor(QPalette::PlaceholderText, t("textSecondary"));
    p.setColor(QPalette::ToolTipBase, t("surface"));
    p.setColor(QPalette::ToolTipText, t("text"));
    p.setColor(QPalette::Link, t("link"));
    p.setColor(QPalette::LinkVisited, t("link"));
    p.setColor(QPalette::BrightText, t("textOnAccent"));
    p.setColor(QPalette::Accent, t("accent"));
    // Documented difference: the highlight role is also the custom canvases' focus outline (MG-528).
    p.setColor(QPalette::Highlight, t("focus"));
    p.setColor(QPalette::HighlightedText, t("textOnAccent"));
    // Frames and bevels: the border token for edges, the surface for the light side.
    p.setColor(QPalette::Light, t("surface"));
    p.setColor(QPalette::Midlight, t("surface"));
    p.setColor(QPalette::Mid, t("border"));
    p.setColor(QPalette::Dark, t("border"));
    p.setColor(QPalette::Shadow, t("border"));
    // Disabled text (exempt; must not carry meaning).
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, t("textDisabled"));
    return p;
}

QString styleForTheme(const QString& nativeStyle, bool lightTheme, Qt::ColorScheme scheme) {
    // Styles that take colours from the colour scheme instead of the palette (Windows 11: Light is light, anything
    // else is drawn dark).
    const bool schemeDriven = nativeStyle.compare(QLatin1String("windows11"), Qt::CaseInsensitive) == 0;
    if (!schemeDriven) return nativeStyle;
    const bool styleLight = scheme == Qt::ColorScheme::Light;
    return styleLight == lightTheme ? nativeStyle : QStringLiteral("fusion");
}

QString matchApplicationStyle(const QString& theme) {
    static QString native;   // the style the application uses when the studio does not override it
    static QString applied;  // the style this function left in place last time
    const QString current = QApplication::style()->name();
    if (native.isEmpty() || current.compare(applied, Qt::CaseInsensitive) != 0) native = current;  // set elsewhere since
    const QString want = styleForTheme(native, themeKey(theme) == QLatin1String("light"), QGuiApplication::styleHints()->colorScheme());
    if (current.compare(want, Qt::CaseInsensitive) != 0)
        if (QStyle* s = QStyleFactory::create(want)) QApplication::setStyle(s);
    applied = QApplication::style()->name();
    return applied;
}

QList<ContrastRow> contrastAudit(const QPalette& pal, const QString& name) {
    const QString theme = themeKey(name);
    QList<ContrastRow> rows;
    auto add = [&](const QString& fgName, const QColor& fg, const QString& bgName, const QColor& bg, const QString& kind) {
        ContrastRow r;
        r.theme = theme;
        r.foreground = fgName;
        r.background = bgName;
        r.kind = kind;
        // A translucent foreground (e.g. the toolkit's default placeholder text) is measured as it is seen: blended
        // over its background.
        roll::Rgba f = rgba(fg);
        f.a = std::uint8_t(fg.alpha());
        r.ratio = roll::contrastRatio(roll::blendOver(f, rgba(bg)), rgba(bg));
        r.target = kind == "text" ? 4.5 : kind == "nontext" ? 3.0 : 0.0;
        r.pass = kind == "exempt" || r.ratio >= r.target;
        rows << r;
    };
    auto role = [&](QPalette::ColorRole r) { return pal.color(QPalette::Active, r); };
    add("WindowText", role(QPalette::WindowText), "Window", role(QPalette::Window), "text");
    add("Text", role(QPalette::Text), "Base", role(QPalette::Base), "text");
    add("Text", role(QPalette::Text), "AlternateBase", role(QPalette::AlternateBase), "text");
    add("ButtonText", role(QPalette::ButtonText), "Button", role(QPalette::Button), "text");
    add("HighlightedText", role(QPalette::HighlightedText), "Highlight", role(QPalette::Highlight), "text");
    add("ToolTipText", role(QPalette::ToolTipText), "ToolTipBase", role(QPalette::ToolTipBase), "text");
    add("PlaceholderText", role(QPalette::PlaceholderText), "Base", role(QPalette::Base), "text");
    add("Link", role(QPalette::Link), "Base", role(QPalette::Base), "text");
    add("Link", role(QPalette::Link), "Window", role(QPalette::Window), "text");
    add("LinkVisited", role(QPalette::LinkVisited), "Base", role(QPalette::Base), "text");
    add("Highlight (focus and selection)", role(QPalette::Highlight), "Base", role(QPalette::Base), "nontext");
    add("Highlight (focus and selection)", role(QPalette::Highlight), "Window", role(QPalette::Window), "nontext");
    add("Dark (control borders)", role(QPalette::Dark), "Window", role(QPalette::Window), "nontext");
    add("Dark (control borders)", role(QPalette::Dark), "Base", role(QPalette::Base), "nontext");
    // The custom canvases (piano roll and arrangement timeline) use the token colours of the same theme.
    const auto& tp = roll::TrackPalette::builtin();
    const roll::Theme rt = rollTheme(theme);
    auto canvas = [&](const char* n) { return qcolor(tp.themeColor(rt, n)); };
    add("canvas text", canvas("text"), "canvas", canvas("canvas"), "text");
    add("canvas text", canvas("text"), "canvasAlt", canvas("canvasAlt"), "text");
    add("canvas gridBar", canvas("gridBar"), "canvas", canvas("canvas"), "nontext");
    add("canvas focus", canvas("focus"), "canvas", canvas("canvas"), "nontext");
    add("WindowText (disabled)", pal.color(QPalette::Disabled, QPalette::WindowText), "Window", pal.color(QPalette::Disabled, QPalette::Window), "exempt");
    add("Text (disabled)", pal.color(QPalette::Disabled, QPalette::Text), "Base", pal.color(QPalette::Disabled, QPalette::Base), "exempt");
    return rows;
}

QString contrastAuditMarkdown(const QList<ContrastRow>& rows) {
    QString out = "| Theme | Foreground | Background | Kind | Ratio | Target | Result |\n|---|---|---|---|---|---|---|\n";
    for (const auto& r : rows) {
        const QString target = r.kind == "exempt" ? QStringLiteral("exempt") : QString::number(r.target, 'f', 1) + ":1";
        const QString result = r.kind == "exempt" ? QStringLiteral("exempt") : r.pass ? QStringLiteral("pass") : QStringLiteral("below target");
        out += QString("| %1 | %2 | %3 | %4 | %5:1 | %6 | %7 |\n")
                   .arg(r.theme, r.foreground, r.background, r.kind, QString::number(r.ratio, 'f', 2), target, result);
    }
    return out;
}

}  // namespace mg::gui
