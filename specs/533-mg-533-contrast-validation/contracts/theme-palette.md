# Contract: MG-533 theme palette and contrast audit (`src/gui/theme_palette.h`)

```cpp
namespace mg::gui {
QPalette tokenPalette(const QString& theme);  // "light" | "dark" | "high-contrast" (else light)
struct ContrastRow { QString theme, foreground, background, kind; double ratio = 0, target = 0; bool pass = false; };
QList<ContrastRow> contrastAudit(const QPalette& palette, const QString& theme);
QString contrastAuditMarkdown(const QList<ContrastRow>& rows);
}
```

`MainWindow::applyTheme(name)` sets `tokenPalette(name)` on the window and its children. The document
`docs/round3/ux/contrast-audit.md` holds `contrastAuditMarkdown` of the three themes between
`<!-- contrast-audit:begin -->` and `<!-- contrast-audit:end -->`.
