#pragma once
// MG-533 studio theme palette and contrast audit. The studio's light, dark and high-contrast themes take their colours
// from the MG-312 design tokens (docs/lab/engineering/rounds/round3/design/tokens.json, embedded in the build) following the token file's Qt
// role table, with one documented difference: the highlight role carries the `focus` token (and highlighted text
// `textOnAccent`) because the custom canvases draw their focus outline in the highlight colour (MG-528).
// The audit reads the colours a widget actually holds and computes WCAG 2.2 contrast ratios against design targets:
// 4.5:1 for normal text, 3:1 for focus, selection and boundaries. Design targets only; no conformance claim.
#include <QList>
#include <QPalette>
#include <QString>

namespace mg::gui {

QPalette tokenPalette(const QString& theme);  // "light" | "dark" | "high-contrast" (anything else: light)

// Light-theme fix (MG-302 native capture, owner "Fix light-theme bug"): the Windows 11 style draws control faces and
// labels from the toolkit colour scheme, not from the palette, and treats any scheme other than Light as dark. Under
// the light token theme with the dark Windows scheme it drew white labels on light faces. The studio therefore asks
// the toolkit for the colour scheme of the theme (light theme: Light; dark and high contrast: Dark) and keeps a
// scheme-driven style only while the effective scheme agrees with the theme; otherwise it uses Fusion, which draws
// every standard control from the token palette.
// The style to use for a theme: `nativeStyle` (the application's style before the first theme was applied) when it
// does not depend on the colour scheme or when `scheme` agrees with the theme, else "fusion". Pure.
QString styleForTheme(const QString& nativeStyle, bool lightTheme, Qt::ColorScheme scheme);
// Applies styleForTheme to the application for `theme` with the current effective colour scheme. Call before setting
// the token palette (changing the style resets the application palette). Returns the style name in use.
QString matchApplicationStyle(const QString& theme);

struct ContrastRow {
    QString theme, foreground, background, kind;  // kind: text | nontext | exempt
    double ratio = 0.0;                            // unrounded
    double target = 0.0;                           // 4.5, 3.0, or 0 for exempt rows
    bool pass = false;
};

// Rows for the palette's active colour group, the disabled text group (exempt) and the custom canvases (roll and
// timeline token colours of the same theme).
QList<ContrastRow> contrastAudit(const QPalette& palette, const QString& theme);
QString contrastAuditMarkdown(const QList<ContrastRow>& rows);

}  // namespace mg::gui
