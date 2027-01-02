// Qt-free Review hub check (MG-600): links only mg_core; runs in every preset including core-only.
// - table: seven sections in the designed order with keys 1..7, unique ids, letters A..Z unique per section, purposes
//   in plain words of at most 200 characters, every view and action naming an existing section and view;
// - catalogue: every item homed on Review in resources/ux/ia-catalogue.json (argv[1]) has exactly one route of at most
//   2 steps whose section, view and action exist, and no route names an item that is not homed on Review;
// - preference: stored section parsed with the Approvals default; History is the Ctrl+5 section.
#include "mg_test_main.h"
#include <cctype>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/shell/review_hub.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell::review;

namespace {
std::string g_catalogue;

int table() {
    const auto errors = validate();
    for (const auto& e : errors) std::fprintf(stderr, "table: %s\n", e.c_str());
    CHECK(errors.empty());
    const char* order[] = {"approvals", "proposals", "compare", "alternatives", "analysis", "findings", "history"};
    CHECK(sections().size() == 7);
    for (int i = 0; i < 7; ++i) {
        CHECK(sections()[std::size_t(i)].id == order[i]);
        CHECK(sections()[std::size_t(i)].key == i + 1);
        CHECK(!sections()[std::size_t(i)].purpose.empty() && sections()[std::size_t(i)].purpose.size() <= 200);
        CHECK(!actionsOf(order[i]).empty());
    }
    std::set<std::string_view> ids;
    for (const auto& v : views()) CHECK(ids.insert(v.id).second && findSection(v.section));
    for (const auto& a : actions()) {
        CHECK(ids.insert(a.id).second && findSection(a.section));
        CHECK(a.letter >= 'A' && a.letter <= 'Z');
        if (a.kind == ActionKind::View) CHECK(findView(a.target) && findView(a.target)->section == a.section);
        CHECK(actionText(a).rfind(std::string("[") + a.letter + "] ", 0) == 0);
    }
    for (const auto& s : sections()) {
        std::set<char> letters;
        for (const auto* a : actionsOf(s.id)) CHECK(letters.insert(a->letter).second);
        CHECK(letters.size() <= 26);
    }
    // Inbox verbs and commands.
    for (const char* verb : {"approve", "reject", "compare", "refresh"}) {
        bool found = false;
        for (const auto* a : actionsOf("approvals")) found = found || (a->kind == ActionKind::Inbox && a->target == verb);
        CHECK(found);
    }
    for (const char* cmd : {"actionRestoreVersion", "actionSwitchBranch", "actionMergeFromBranch", "actionSearchHistory",
                            "actionBackupNow", "actionBackupNamed", "actionBackupStatus"}) {
        bool found = false;
        for (const auto* a : actionsOf("history")) found = found || (a->kind == ActionKind::Command && a->target == cmd);
        CHECK(found);
    }
    return 0;
}

int catalogue() {
    std::ifstream in(g_catalogue, std::ios::binary);
    CHECK(in.good());
    std::stringstream ss;
    ss << in.rdbuf();
    auto parsed = mg::Json::parse(ss.str());
    CHECK(parsed.ok());
    const mg::Json doc = parsed.value();
    std::set<std::string> review;
    for (const auto& item : doc["items"].asArray()) {
        const std::string target = item["home"]["target"].asString();
        const std::string head = target.substr(0, target.find('/'));
        if (head == "review") review.insert(item["id"].asString());
    }
    CHECK(review.size() == 48);  // with Salvage report (review/history)
    int one = 0, two = 0;
    for (const auto& id : review) {
        auto r = routeFor(id);
        if (!r) std::fprintf(stderr, "no route: %s\n", id.c_str());
        CHECK(r.has_value());
        CHECK(r->steps >= 1 && r->steps <= kMaxReviewSteps);
        CHECK(findSection(r->section));
        if (!r->view.empty()) CHECK(findView(r->view) && findView(r->view)->section == r->section);
        if (!r->action.empty()) CHECK(findAction(r->action) && findAction(r->action)->section == r->section);
        (r->steps == 1 ? one : two)++;
    }
    for (auto id : routedItems()) {
        if (!review.count(std::string(id))) std::fprintf(stderr, "routed but not on Review: %.*s\n", int(id.size()), id.data());
        CHECK(review.count(std::string(id)) == 1);
    }
    CHECK(routedItems().size() == review.size());
    CHECK(!routeFor("dock:dockTracks").has_value());
    std::printf("catalogue: %zu Review items routed (%d in 1 step, %d in 2 steps)\n", review.size(), one, two);
    return 0;
}

int preference() {
    static_assert(kReviewSectionKey == "ui/review/section");
    static_assert(kMaxReviewSteps == 2);
    CHECK(defaultSection() == "approvals");
    CHECK(historySection() == "history");
    CHECK(sectionFromPreference("") == "approvals");
    CHECK(sectionFromPreference("nonsense") == "approvals");
    CHECK(sectionFromPreference("History") == "approvals");  // exact ids only
    for (const auto& s : sections()) CHECK(sectionFromPreference(s.id) == s.id);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(shell_review_hub_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: shell_review_hub_check <ia-catalogue.json>\n");
        return 2;
    }
    g_catalogue = argv[1];
    struct Part { const char* name; int (*fn)(); };
    const Part parts[] = {{"table", table}, {"catalogue", catalogue}, {"preference", preference}};
    int failed = 0;
    for (const auto& p : parts) {
        const int rc = p.fn();
        std::printf("[%s] %s\n", rc ? "FAIL" : "ok", p.name);
        failed += rc;
    }
    if (failed) {
        std::printf("shell_review_hub_check: FAILED (%d parts)\n", failed);
        return 1;
    }
    std::printf("shell_review_hub_check: OK (3 parts)\n");
    return 0;
}
