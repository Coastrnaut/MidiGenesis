#pragma once
// MG-533 studio theme palette and contrast audit. The studio's light, dark and high-contrast themes take their colours
// from the MG-312 design tokens (docs/round3/design/tokens.json, embedded in the build) following the token file's Qt
// role table, with one documented difference: the highlight role carries the `focus` token (and highlighted text
// `textOnAccent`) because the custom canvases draw their focus outline in the highlight colour (MG-528).
// The audit reads the colours a widget actually holds and computes WCAG 2.2 contrast ratios against design targets:
// 4.5:1 for normal text, 3:1 for focus, selection and boundaries. Design targets only; no conformance claim.
#include <QList>
#include <QPalette>
#include <QString>

namespace mg::gui {

QPalette tokenPalette(const QString& theme);  // "light" | "dark" | "high-contrast" (anything else: light)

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
