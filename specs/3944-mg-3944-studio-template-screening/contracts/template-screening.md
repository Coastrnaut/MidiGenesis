# Contract: template screening in the prompt template panel

src/gui/template_panel.h (namespace mg::gui, class TemplatePanel):
- `static QString screeningRowSuffix(const composer::PromptTemplate& t);` per data-model.md
- `static QString screeningAreaText(const composer::PromptTemplate& t);` the template part of the area
- `QString screeningText() const;` the area label's text
- `QString rowText(int row) const;` and `QString rowToolTip(int row) const;`
- `void setTemplateSourceForTest(std::vector<composer::PromptTemplate> templates);` replaces the list source (tests only)

Widgets: label `promptTemplateScreening` (accessible description "Template screening", its text is the spoken name; word wrap) directly under
`promptTemplateDescription`; each list item's text ends with the row suffix and its tooltip holds `screeningAreaText`.

Unchanged: filtering (with the seam, the same id/name/description rule, ASCII case-insensitive), selection, preview,
apply, status line messages.
