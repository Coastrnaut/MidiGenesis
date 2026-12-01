#pragma once
// Composer accessibility catalogue (MG-465). Contract: specs/465-mg-465-composer-accessibility/contracts/composer-access.md.
// The AI composer tabs of the Studio 2.0 shell in display order (after the MG-399 Session and Workbench tabs) and the
// composer controls that a keyboard and screen-reader user must reach, by kind: prompt (describe and instruct), approval
// (decide), progress (run and watch) and error (understand and recover). The GUI test walks the live window against this
// table: every control present, named, Tab-reachable or a named status text, with access keys that never equal a
// menu-bar access key. Part of mg_core: no Qt.
#include <string_view>
#include <vector>

namespace mg::shell {

enum class ComposerControlKind { Prompt, Approval, Progress, Error };
std::string_view composerControlKindName(ComposerControlKind k);  // prompt | approval | progress | error

struct ComposerTab {
    std::string_view id;     // `mgTab` property of the tab page
    std::string_view label;  // tab text
    bool needsWorkspace = false;  // created when shown with a song workspace open
    bool needsSession = false;    // bound to the latest open song session
};

struct ComposerControl {
    std::string_view tab;     // ComposerTab id
    std::string_view object;  // objectName inside the tab
    ComposerControlKind kind = ComposerControlKind::Prompt;
    bool status = false;      // a read-only status text exposed by name (not Tab-focusable)
};

const std::vector<ComposerTab>& composerTabs();
const std::vector<ComposerControl>& composerControls();
const ComposerTab* findComposerTab(std::string_view id);

}  // namespace mg::shell
