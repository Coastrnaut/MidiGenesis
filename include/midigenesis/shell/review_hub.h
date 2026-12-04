#pragma once
// Round 4 Review hub (MG-600). Qt-free table (mg_core) of the Review page's sections, views and actions and of the route
// from every MG-584 catalogue item homed on Review (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json) to the section, view or action that
// shows it. Contract: specs/600-mg-600-review-hub/contracts/review-hub.md.
//
// A step is one activation that changes what is shown: choosing a section is step 1; choosing a view or running a
// command of that section is step 2. Dialogs count as reached when the control that opens them is shown. Selecting the
// item to act on inside a view (a row of the inbox) chooses the target and is not a step.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell::review {

enum class ActionKind : std::uint8_t {
    Command,  // runs the window command with object name `target` (same enabled state and confirmations)
    View,     // shows view `target` (and inner tab `subview` of a tabbed host)
    Inbox     // acts on the approval inbox: target "approve", "reject", "compare", "refresh"
};

struct Section {
    std::string_view id, label, purpose;
    int key;  // Alt+key
};

struct View {
    std::string_view id, section, label, item;  // item: catalogue id the view hosts
};

struct Action {
    std::string_view id, section, label;
    char letter;  // runs the action while the section's action bar has focus; unique within the section
    ActionKind kind;
    std::string_view target, subview, item;  // item: catalogue id served ("" for helper actions)
};

struct Route {
    std::string_view section, view, action;  // view and/or action empty when the section itself is the target
    int steps = 0;
};

inline constexpr std::string_view kReviewSectionKey = "ui/review/section";  // per-user view preference
inline constexpr int kMaxReviewSteps = 2;

const std::vector<Section>& sections();
const std::vector<View>& views();
const std::vector<Action>& actions();
const Section* findSection(std::string_view id);
const View* findView(std::string_view id);
const Action* findAction(std::string_view id);
std::vector<const View*> viewsOf(std::string_view section);
std::vector<const Action*> actionsOf(std::string_view section);
// The route for a catalogue item homed on Review (46 items), or nullopt for any other id.
std::optional<Route> routeFor(std::string_view catalogueItem);
std::vector<std::string_view> routedItems();
std::string_view historySection();  // "history" (Ctrl+5)
std::string_view defaultSection();  // "approvals"
// The stored section, or the default for an empty or unknown value.
std::string_view sectionFromPreference(std::string_view stored);
std::string actionText(const Action& a);  // "[L] Label"
// Consistency of the table; empty when consistent.
std::vector<std::string> validate();

}  // namespace mg::shell::review
