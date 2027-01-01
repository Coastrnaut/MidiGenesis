// Round 4 Review hub table (MG-600). See include/midigenesis/shell/review_hub.h.
#include "midigenesis/shell/review_hub.h"

#include <algorithm>
#include <map>
#include <set>

namespace mg::shell::review {

namespace {
using K = ActionKind;

// Dialogs homed on Review and the action that opens them (their route is the opener's route).
struct DialogRoute {
    std::string_view dialog, action;
};
const std::vector<DialogRoute>& dialogRoutes() {
    static const std::vector<DialogRoute> d = {
        {"dialog:QFileDialog:Add reference file", "review.analysis.evaluation"},
        {"dialog:QFileDialog:Export evaluation", "review.analysis.evaluation"},
        {"dialog:HistorySearchDialog", "review.history.search"},
        {"dialog:MergeDialog", "review.history.merge"},
        {"dialog:QInputDialog:Named backup", "review.history.backupNamed"},
        {"dialog:QInputDialog:Promote candidate", "review.compare.promote"},
        {"dialog:QInputDialog:Restore version", "review.history.restore"},
        {"dialog:QInputDialog:Switch branch", "review.history.switchBranch"},
        {"dialog:QMessageBox:Backup status", "review.history.backupStatus"},
        {"dialog:QMessageBox:Promote candidate", "review.compare.promote"},
        {"dialog:QMessageBox:Reset choices", "review.compare.preferences"},
        {"dialog:QMessageBox:Restore version", "review.history.restore"},
        {"dialog:QMessageBox:Send again", "review.compare.revision"},
    };
    return d;
}
}  // namespace

const std::vector<Section>& sections() {
    static const std::vector<Section> s = {
        {"approvals", "Approvals", "Plans, candidates and milestones waiting for your decision: approve, reject or compare them.", 1},
        {"proposals", "Proposals", "Proposals from the composer workbench and the details of one proposal.", 2},
        {"compare", "Compare", "Compare candidates: differences, side by side, A/B listening, metrics, notes, ranking and promotion.", 3},
        {"alternatives", "Alternatives", "Variations of the song and variant generation for a task.", 4},
        {"analysis", "Analysis", "Symbolic summary, quality and evaluation of the notes; estimates, not a judgement of taste.", 5},
        {"findings", "AI findings", "What the AI roles reviewed and found: coverage, findings, conflicts and results.", 6},
        {"history", "History", "Versions, backups, branches, merges, history search and timeline comparison of versions.", 7},
    };
    return s;
}

const std::vector<View>& views() {
    static const std::vector<View> v = {
        {"approvals", "approvals", "Approval inbox", "tab:dockComposer/approvals"},
        {"workbench", "proposals", "Workbench proposals", "tab:dockComposer/workbench"},
        {"proposal", "proposals", "Proposal details", "tab:dockComposer/proposal"},
        {"compare", "compare", "Compare candidates", "dock:dockCompare"},
        {"variations", "alternatives", "Variations", "dock:dockVariations"},
        {"variants", "alternatives", "Variant generation", "tab:dockComposer/variants"},
        {"summary", "analysis", "Summary", "page:analyze"},
        {"quality", "analysis", "Quality", "dock:dockQuality"},
        {"evaluation", "analysis", "Evaluation", "dock:dockEvaluation"},
        {"roles", "findings", "Role views", ""},  // the Roles host is anchored in Panels > AI roles; its review views route here
        {"versions", "history", "Versions", "page:history"},
        {"timeline", "history", "Timeline comparison", "panel:TimelineComparePanel"},
    };
    return v;
}

const std::vector<Action>& actions() {
    static const std::vector<Action> a = {
        // Approvals
        {"review.approvals.approve", "approvals", "Approve", 'A', K::Inbox, "approve", "", ""},
        {"review.approvals.reject", "approvals", "Reject", 'R', K::Inbox, "reject", "", ""},
        {"review.approvals.compare", "approvals", "Compare with base", 'C', K::Inbox, "compare", "", ""},
        {"review.approvals.refresh", "approvals", "Refresh the inbox", 'F', K::Inbox, "refresh", "", ""},
        // Proposals
        {"review.proposals.workbench", "proposals", "Workbench proposals", 'W', K::View, "workbench", "", ""},
        {"review.proposals.proposal", "proposals", "Proposal details", 'P', K::View, "proposal", "", ""},
        // Compare
        {"review.compare.browser", "compare", "Candidates", 'C', K::View, "compare", "browser", "tab:dockCompare/browser"},
        {"review.compare.diff", "compare", "Differences", 'D', K::View, "compare", "diff", "tab:dockCompare/diff"},
        {"review.compare.sideBySide", "compare", "Side by side", 'S', K::View, "compare", "side_by_side", "tab:dockCompare/side_by_side"},
        {"review.compare.ab", "compare", "A/B listening", 'A', K::View, "compare", "ab", "tab:dockCompare/ab"},
        {"review.compare.metrics", "compare", "Metric comparison", 'M', K::View, "compare", "metrics", "tab:dockCompare/metrics"},
        {"review.compare.notes", "compare", "Candidate notes", 'N', K::View, "compare", "notes", "tab:dockCompare/notes"},
        {"review.compare.preferences", "compare", "Preferences", 'F', K::View, "compare", "preferences", "tab:dockCompare/preferences"},
        {"review.compare.revision", "compare", "Revision requests", 'R', K::View, "compare", "revision", "tab:dockCompare/revision"},
        {"review.compare.ranking", "compare", "Ranking", 'K', K::View, "compare", "ranking", "tab:dockCompare/ranking"},
        {"review.compare.promote", "compare", "Promote candidate...", 'O', K::Command, "actionPromoteCandidate", "", "action:actionPromoteCandidate"},
        {"review.compare.decisions", "compare", "Candidate decisions...", 'E', K::Command, "actionCandidateDecisions", "", "action:actionCandidateDecisions"},
        // Alternatives
        {"review.alternatives.variations", "alternatives", "Variations", 'V', K::View, "variations", "", ""},
        {"review.alternatives.variants", "alternatives", "Variant generation", 'G', K::View, "variants", "", ""},
        {"review.alternatives.make", "alternatives", "Make variations", 'M', K::Command, "actionMakeVariations", "", "action:actionMakeVariations"},
        // Analysis
        {"review.analysis.summary", "analysis", "Summary", 'S', K::View, "summary", "", ""},
        {"review.analysis.quality", "analysis", "Quality", 'Q', K::View, "quality", "", ""},
        {"review.analysis.evaluation", "analysis", "Evaluation", 'E', K::View, "evaluation", "", ""},
        // AI findings
        {"review.findings.coverage", "findings", "Review coverage", 'C', K::View, "roles", "coverage", "tab:dockRoles/coverage"},
        {"review.findings.findings", "findings", "Findings", 'F', K::View, "roles", "findings", "tab:dockRoles/findings"},
        {"review.findings.conflicts", "findings", "Conflicts", 'O', K::View, "roles", "conflicts", "tab:dockRoles/conflicts"},
        {"review.findings.results", "findings", "Results", 'R', K::View, "roles", "results", "tab:dockRoles/results"},
        // History
        {"review.history.versions", "history", "Versions", 'V', K::View, "versions", "", ""},
        {"review.history.timeline", "history", "Timeline comparison", 'T', K::View, "timeline", "", ""},
        {"review.history.undo", "history", "Undo", 'U', K::Command, "actionUndo", "", ""},
        {"review.history.redo", "history", "Redo", 'Y', K::Command, "actionRedo", "", ""},
        {"review.history.restore", "history", "Restore version...", 'R', K::Command, "actionRestoreVersion", "", "action:actionRestoreVersion"},
        {"review.history.switchBranch", "history", "Switch branch...", 'W', K::Command, "actionSwitchBranch", "", "action:actionSwitchBranch"},
        {"review.history.merge", "history", "Merge from branch...", 'M', K::Command, "actionMergeFromBranch", "", "action:actionMergeFromBranch"},
        {"review.history.search", "history", "Search history...", 'H', K::Command, "actionSearchHistory", "", "action:actionSearchHistory"},
        {"review.history.backupNow", "history", "Back up now", 'B', K::Command, "actionBackupNow", "", "action:actionBackupNow"},
        {"review.history.backupNamed", "history", "Create named backup...", 'N', K::Command, "actionBackupNamed", "", "action:actionBackupNamed"},
        {"review.history.backupStatus", "history", "Backup status...", 'S', K::Command, "actionBackupStatus", "", "action:actionBackupStatus"},
        {"review.history.salvageReport", "history", "Salvage report...", 'L', K::Command, "actionSalvageReport", "", "action:actionSalvageReport"},  // as File > Salvage Report...
    };
    return a;
}

const Section* findSection(std::string_view id) {
    for (const auto& s : sections())
        if (s.id == id) return &s;
    return nullptr;
}
const View* findView(std::string_view id) {
    for (const auto& v : views())
        if (v.id == id) return &v;
    return nullptr;
}
const Action* findAction(std::string_view id) {
    for (const auto& a : actions())
        if (a.id == id) return &a;
    return nullptr;
}
std::vector<const View*> viewsOf(std::string_view section) {
    std::vector<const View*> out;
    for (const auto& v : views())
        if (v.section == section) out.push_back(&v);
    return out;
}
std::vector<const Action*> actionsOf(std::string_view section) {
    std::vector<const Action*> out;
    for (const auto& a : actions())
        if (a.section == section) out.push_back(&a);
    return out;
}

namespace {
// The action that shows view `viewId` as a whole (no inner tab), if any.
const Action* viewAction(std::string_view viewId) {
    for (const auto& a : actions())
        if (a.kind == K::View && a.target == viewId && a.subview.empty()) return &a;
    return nullptr;
}
std::optional<Route> routeOfAction(const Action& a) { return Route{a.section, a.kind == K::View ? a.target : "", a.id, 2}; }
}  // namespace

std::optional<Route> routeFor(std::string_view item) {
    if (item.empty()) return std::nullopt;
    for (const auto& a : actions())
        if (a.item == item) return routeOfAction(a);
    for (const auto& v : views()) {
        if (v.item != item) continue;
        if (viewsOf(v.section).size() == 1) return Route{v.section, v.id, "", 1};
        if (const Action* a = viewAction(v.id)) return Route{v.section, v.id, a->id, 2};
        return std::nullopt;
    }
    for (const auto& d : dialogRoutes())
        if (d.dialog == item)
            if (const Action* a = findAction(d.action)) return routeOfAction(*a);
    return std::nullopt;
}

std::vector<std::string_view> routedItems() {
    std::set<std::string_view> s;
    for (const auto& a : actions())
        if (!a.item.empty()) s.insert(a.item);
    for (const auto& v : views())
        if (!v.item.empty()) s.insert(v.item);
    for (const auto& d : dialogRoutes()) s.insert(d.dialog);
    return {s.begin(), s.end()};
}

std::string_view historySection() { return "history"; }
std::string_view defaultSection() { return "approvals"; }

std::string_view sectionFromPreference(std::string_view stored) {
    if (const Section* s = findSection(stored)) return s->id;
    return defaultSection();
}

std::string actionText(const Action& a) { return std::string("[") + a.letter + "] " + std::string(a.label); }

std::vector<std::string> validate() {
    std::vector<std::string> e;
    std::set<std::string_view> ids;
    int key = 1;
    for (const auto& s : sections()) {
        if (!ids.insert(s.id).second) e.push_back("duplicate section " + std::string(s.id));
        if (s.key != key++) e.push_back("section key out of order: " + std::string(s.id));
        if (s.purpose.empty() || s.purpose.size() > 200) e.push_back("section purpose length: " + std::string(s.id));
    }
    std::set<std::string_view> viewIds;
    for (const auto& v : views()) {
        if (!viewIds.insert(v.id).second) e.push_back("duplicate view " + std::string(v.id));
        if (!findSection(v.section)) e.push_back("view without section " + std::string(v.id));
        if (viewsOf(v.section).size() > 1 && !viewAction(v.id)) e.push_back("view without view action " + std::string(v.id));
    }
    std::map<std::string_view, std::set<char>> letters;
    std::set<std::string_view> actionIds, items;
    for (const auto& a : actions()) {
        if (!actionIds.insert(a.id).second) e.push_back("duplicate action " + std::string(a.id));
        if (!findSection(a.section)) e.push_back("action without section " + std::string(a.id));
        if (a.letter < 'A' || a.letter > 'Z') e.push_back("action letter " + std::string(a.id));
        if (!letters[a.section].insert(a.letter).second) e.push_back("duplicate letter in " + std::string(a.section) + ": " + std::string(a.id));
        if (a.kind == K::View && (!findView(a.target) || findView(a.target)->section != a.section))
            e.push_back("view action target " + std::string(a.id));
        if (a.target.empty()) e.push_back("action without target " + std::string(a.id));
        if (!a.item.empty() && !items.insert(a.item).second) e.push_back("item served twice " + std::string(a.item));
    }
    for (const auto& v : views())
        if (!v.item.empty() && !items.insert(v.item).second) e.push_back("item served twice " + std::string(v.item));
    for (const auto& d : dialogRoutes()) {
        if (!findAction(d.action)) e.push_back("dialog opener missing " + std::string(d.dialog));
        if (!items.insert(d.dialog).second) e.push_back("item served twice " + std::string(d.dialog));
    }
    if (!findSection(historySection()) || !findSection(defaultSection())) e.push_back("default or history section missing");
    return e;
}

}  // namespace mg::shell::review
