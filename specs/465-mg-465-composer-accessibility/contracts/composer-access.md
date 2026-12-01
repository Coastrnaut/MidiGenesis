# Contract: composer accessibility (MG-465)

Header `include/midigenesis/shell/composer_access.h` (mg_core, namespace `mg::shell`):

```cpp
enum class ComposerControlKind { Prompt, Approval, Progress, Error };
std::string_view composerControlKindName(ComposerControlKind k);  // prompt | approval | progress | error
struct ComposerTab { std::string_view id, label; bool needsWorkspace, needsSession; };
struct ComposerControl { std::string_view tab, object; ComposerControlKind kind; bool status; };
const std::vector<ComposerTab>& composerTabs();          // display order after Session and Workbench
const std::vector<ComposerControl>& composerControls();
const ComposerTab* findComposerTab(std::string_view id);
```

GUI (`src/gui/composer_tabs.h`): `WorkspacePanelHost(QString tabId, Factory, ServicesSource, QWidget*)`; `panel()`;
`ensurePanel()` (creates when a workspace is open; returns the panel or null); placeholder label `composerHostPlaceholder`
with text naming what to open. `ComposerServices` holds the per-workspace services. Panels: `OfflineFallbackPanel` and
`CostTokenPanel` signal `statusPosted(QString text, bool assertive)`.

Rules: catalogued tabs appear in `composerTabs` order after Session and Workbench; catalogued controls exist after
`ensurePanel()` with a workspace; no composer access key equals a live menu-bar access key.
