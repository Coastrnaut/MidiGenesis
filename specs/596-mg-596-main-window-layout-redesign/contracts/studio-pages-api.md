# Contract: Studio pages API (MG-596) for MG-598..MG-602

Header: `src/gui/studio_pages.h`; owner: `StudioShell::studioPages()` (null in the classic shell).

| Call | Behaviour |
|---|---|
| `pageWidget(StudioPage)` | centre widget: createPage, editPage, arrangePage, reviewPage |
| `pageTabs()` | the `workspaceTabs` bar (4 tabs, data = page id) |
| `current()` | page of the current workspace |
| `showPage(page, source)` | dispatches actionWorkspaceCompose/Edit/Arrange/Analyze; returns to the Studio tab first |
| `addToPage(page, dock, area, levels)` | dock must have an object name; shown by that page's layout (Both or ProfessionalOnly) and hidden on other pages unless they list it; false otherwise |
| `addedPanels(page, level)` | names added for that page and level |
| `addReviewSection(id, label, widget)` | appends a Review section; -1 for empty/taken id or null widget |
| `showReviewSection(id)` | switches to Review and that section ("history" sets the History workspace, others Analyze) |
| `reviewSection()` / `reviewSectionIds()` | current id / all ids |
| signals `pageChanged(int)`, `reviewSectionChanged(QString)` | emitted after the view changed |

Rules: never changes the song, revision, selection, locks or transport; docks created by callers use a literal object
name in their own file and are catalogued in docs/round4/ux/ia-catalogue.json.

Core (`midigenesis/shell/pages.h`, Qt-free): page ids, mapping, built panel docks, `panelRefForItem`, `stepsToPanel`.
Catalogue (`midigenesis/shell/ia_catalogue.h`): `iaCatalogue()` embedded, `parseIaCatalogue(text)`.
