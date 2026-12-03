// MG-465 composer accessibility catalogue (Qt-free): tabs unique and ordered, every control's tab exists, (tab, object)
// pairs unique, all four kinds present for keyboard users, hosted tabs that need a session also need a workspace.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/composer_access.h"

using namespace mg::shell;

#define CA_CHECK(x) do { if (!(x)) { std::printf("composer_access_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

MG_TEST_MAIN(composer_access_check) {
    const auto& tabs = composerTabs();
    const auto& controls = composerControls();
    CA_CHECK(tabs.size() >= 10);
    CA_CHECK(controls.size() >= 20);
    std::set<std::string> ids, labels;
    for (const auto& t : tabs) {
        CA_CHECK(!t.id.empty() && !t.label.empty());
        CA_CHECK(ids.insert(std::string(t.id)).second);
        CA_CHECK(labels.insert(std::string(t.label)).second);
        if (t.needsSession) CA_CHECK(t.needsWorkspace);
        CA_CHECK(findComposerTab(t.id) == &t);
    }
    CA_CHECK(findComposerTab("no-such-tab") == nullptr);
    // The MG-462/MG-463 tabs keep their ids.
    CA_CHECK(findComposerTab("offline_fallback") && findComposerTab("cost_tokens"));
    std::set<std::string> pairs;
    int kinds[4] = {0, 0, 0, 0};
    int operable = 0;
    for (const auto& c : controls) {
        CA_CHECK(findComposerTab(c.tab) != nullptr);
        CA_CHECK(!c.object.empty());
        CA_CHECK(pairs.insert(std::string(c.tab) + "/" + std::string(c.object)).second);
        ++kinds[static_cast<int>(c.kind)];
        if (!c.status) ++operable;
    }
    for (int k = 0; k < 4; ++k) CA_CHECK(kinds[k] >= 3);
    CA_CHECK(operable >= 12);
    CA_CHECK(composerControlKindName(ComposerControlKind::Approval) == "approval");
    CA_CHECK(composerControlKindName(ComposerControlKind::Error) == "error");
    std::printf("composer_access_check: OK (%zu tabs, %zu controls: %d prompt, %d approval, %d progress, %d error)\n", tabs.size(),
                controls.size(), kinds[0], kinds[1], kinds[2], kinds[3]);
    return 0;
}
