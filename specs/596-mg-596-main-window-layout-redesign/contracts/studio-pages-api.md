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
| `reviewHub()` | the MG-600 Review hub, the Review page's content (joined 2026-12-02 after MG-600 merged) |
| `showReviewSection(id)` | switches to Review and that hub section ("history" sets the History workspace, others Analyze); false for an unknown id |
| `reviewSection()` / `reviewSectionIds()` | current hub section / the hub's seven section ids |
| signals `pageChanged(int)`, `reviewSectionChanged(QString)` | emitted after the view changed |

Rules: never changes the song, revision, selection, locks or transport; docks created by callers use a literal object
name in their own file and are catalogued in docs/round4/ux/ia-catalogue.json.

Core (`midigenesis/shell/pages.h`, Qt-free): page ids, mapping, built panel docks, `panelRefForItem`, `stepsToPanel`.
Catalogue (`midigenesis/shell/ia_catalogue.h`): `iaCatalogue()` embedded, `parseIaCatalogue(text)`.

Change after MG-600 merged (2026-12-02): the Review page holds the MG-600 hub (`buildReviewHub(window, page,
{adoptPages: true})`); the interim Review section tab widget and `addReviewSection` were removed (no caller: the hub's
sections are a fixed table). Ctrl+5 sets the History workspace, which calls `ReviewHub::showHistory()`; Ctrl+4 from
History opens the hub's default section (Approvals). `LevelPresenter::addReviewHub(hub)` is called when the menus are
installed. Docks whose content the hub adopts open in Review (`StudioShell::showInReviewHub`).
