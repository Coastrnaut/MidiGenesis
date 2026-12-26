// MG-3111: a notes-per-bar range for a regeneration (Steering::perBarLow/perBarHigh). Links only mg_core; offline route, no
// provider, no network.
//   ac01           the preview of a regeneration with 2-4 on a busy and a sparse lead reports a value in [2, 4] and "met";
//   ac01_unchanged a request without a range keeps its bytes, digest and preview text, and a steering without a range writes
//                  no "notes_per_bar"; a stored steering without the key reads as no range;
//   ac01_refusals  a range with a density choice, bounds outside 1 <= low <= high <= 32, and a stored bad range are refused;
//   ac01_planted   the line check rejects three faults: no reshaping, "met" for 8.00 against 2-4, and fresh notes counted alone.
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

#include "midigenesis/generators/steering.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define SR_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

constexpr Tick kBar = mgtest::kModeBar;

// The mode song and a Lead with `perBar` notes a bar in bars 5-8; `lockedPerBar` of them are locked.
Composition song(int perBar, int lockedPerBar = 0) {
    Composition c = mgtest::modeSong();
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 1;
    for (int b = 4; b < 8; ++b)
        for (int i = 0; i < perBar; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar + i * kBar / perBar;
            n.duration = kBar / perBar / 2;
            n.pitch = 72 + (i % 3) * 2;
            n.velocity = 80;
            n.locked = i < lockedPerBar;
            lead.notes.push_back(n);
        }
    c.tracks.push_back(lead);
    return c;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> ws;
    std::optional<SessionService> sessions;
    std::optional<ContextActionService> actions;
    Composition base;
    bool ok = false;
    explicit World(const Composition& c) {
        ws.emplace(WorkspaceService::create(store, "range", ids).take());
        auto person = DocumentBridge::attach(*ws).take();
        ok = person.edit(c, "seed").ok();
        base = ws->snapshot("main").value().envelope.score;
        sessions.emplace(store, ids, mgtest::StepClock{});
        actions.emplace(*ws, *sessions, ids, mgtest::StepClock{});
    }
    ContextActionRequest request(int low, int high) const {
        ContextActionRequest r;
        r.action = ContextActionKind::Regenerate;
        r.target = ContextTargetKind::Selection;
        r.context.surface = ContextSurface::LayeredRoll;
        for (const auto& t : base.tracks)
            if (t.name == "Lead")
                for (const auto& n : t.notes)
                    if (!n.locked) r.context.notes.push_back(n.id);
        r.seed = 1;
        r.steering.perBarLow = low;
        r.steering.perBarHigh = high;
        return r;
    }
};

// The line check: "<X.XX> notes per bar (asked L-H): met" with X inside [L, H]. Returns "" when it holds.
std::string lineHolds(const std::string& text, int low, int high) {
    const std::string asked = " notes per bar (asked " + std::to_string(low) + "-" + std::to_string(high) + "): ";
    const auto at = text.find(asked);
    if (at == std::string::npos) return "no range line in '" + text + "'";
    const auto from = text.rfind(' ', at - 1);
    const double value = std::atof(text.substr(from + 1, at - from - 1).c_str());
    const bool inside = value >= low && value <= high;
    if (text.compare(at + asked.size(), 3, "met") != 0) return "not met: '" + text + "'";
    if (!inside) return "says met for " + std::to_string(value);
    return {};
}

std::string ac01() {
    for (const int perBar : {8, 1}) {
        World w(song(perBar));
        SR_CHECK(w.ok);
        const auto req = w.request(2, 4);
        SR_CHECK(validateContextRequest(req).ok());
        auto p = w.actions->preview("main", req, false);
        SR_CHECK(p.ok());
        SR_CHECK(p.value().changing() >= 1);
        int lines = 0;
        for (const auto& a : p.value().alternatives)
            for (const auto& s : a.steered) {
                std::printf("lead of %d a bar: %s\n", perBar, s.text.c_str());
                const std::string why = lineHolds(s.text, 2, 4);
                SR_CHECK(why.empty());
                SR_CHECK(s.rangeAsked && s.perBar >= 2 && s.perBar <= 4);
                ++lines;
            }
        SR_CHECK(lines >= 1);
        SR_CHECK(p.value().text().find("2-4 notes per bar") != std::string::npos);
    }
    return {};
}

std::string unchanged() {
    World w(song(8));
    SR_CHECK(w.ok);
    auto plain = w.request(0, 0);
    plain.steering.reg = edit::SteerRegister::Higher;
    const std::string bytes = contextRequestToJson(plain).dump();
    SR_CHECK(bytes.find("notes_per_bar") == std::string::npos);
    auto p1 = w.actions->preview("main", plain, false), p2 = w.actions->preview("main", plain, false);
    SR_CHECK(p1.ok() && p2.ok() && p1.value().digest == p2.value().digest && p1.value().text() == p2.value().text());
    SR_CHECK(p1.value().text().find("notes per bar") == std::string::npos);
    // The steering of before: its JSON and its text.
    edit::Steering denser;
    denser.density = edit::SteerDensity::Denser;
    const Json j = edit::steeringToJson(denser);
    SR_CHECK(!j.contains("notes_per_bar"));
    SR_CHECK(denser.text() == "denser");
    auto back = edit::steeringFromJson(j);
    SR_CHECK(back.ok() && !back.value().hasRange() && back.value() == denser);
    // With a range the digest and the stored request differ, and the key reads back.
    const auto ranged = w.request(2, 4);
    SR_CHECK(contextRequestToJson(ranged).dump().find("notes_per_bar") != std::string::npos);
    auto again = edit::steeringFromJson(edit::steeringToJson(ranged.steering));
    SR_CHECK(again.ok() && again.value().perBarLow == 2 && again.value().perBarHigh == 4);
    return {};
}

std::string refusals() {
    World w(song(8));
    SR_CHECK(w.ok);
    const auto code = [](const ContextActionRequest& r) { auto s = validateContextRequest(r); return s.ok() ? std::string("ok") : s.error().code; };
    auto r = w.request(2, 4);
    r.steering.density = edit::SteerDensity::Denser;
    SR_CHECK(code(r) == "ctx.steering");
    for (const auto& [low, high] : std::vector<std::pair<int, int>>{{0, 4}, {1, 33}, {5, 4}, {3, 0}}) {
        r = w.request(low, high);
        SR_CHECK(code(r) == "ctx.steering");
    }
    r = w.request(2, 4);
    r.action = ContextActionKind::Revise;
    SR_CHECK(code(r) == "ctx.steering");
    // Refused before anything is computed: the preview refuses too and stores nothing.
    r = w.request(5, 4);
    SR_CHECK(!w.actions->preview("main", r, false).ok());
    Json bad = edit::steeringToJson(w.request(2, 4).steering);
    bad["notes_per_bar"]["low"] = Json(static_cast<std::int64_t>(3));
    bad["notes_per_bar"]["high"] = Json(static_cast<std::int64_t>(2));
    auto read = edit::steeringFromJson(bad);
    SR_CHECK(!read.ok() && read.error().code == "steer.bad");
    bad["notes_per_bar"]["low"] = Json(2.5);
    bad["notes_per_bar"]["high"] = Json(static_cast<std::int64_t>(4));
    SR_CHECK(!edit::steeringFromJson(bad).ok());
    return {};
}

std::string planted() {
    int rejected = 0;
    // (1) The range step left out: the busy lead measured as the engine left it.
    {
        Composition before = song(8), after = before;
        edit::Steering s;
        s.perBarLow = 2;
        s.perBarHigh = 4;
        for (auto& t : after.tracks)
            if (t.name == "Lead")
                for (auto& n : t.notes) n.id += 100000;  // the same notes, as new ones
        const StableId lead = after.tracks.back().id;
        const auto r = edit::measureSteering(before, after, lead, 4 * kBar, 8 * kBar, s);
        std::printf("planted 1: %s\n", r.text.c_str());
        if (!lineHolds(r.text, 2, 4).empty()) ++rejected;
    }
    // (2) A report that says met for 8.00 a bar.
    if (!lineHolds("Lead: 32 onsets before, 32 now; 8.00 notes per bar (asked 2-4): met", 2, 4).empty()) ++rejected;
    // (3) The fresh notes counted alone: one locked note a bar and one fresh one give 2 a bar, the fresh alone 1.
    {
        Composition before = song(2, 1), after = before;
        for (auto& t : after.tracks)
            if (t.name == "Lead")
                for (auto& n : t.notes)
                    if (!n.locked) n.id += 100000;
        edit::Steering s;
        s.perBarLow = 2;
        s.perBarHigh = 4;
        const auto r = edit::measureSteering(before, after, after.tracks.back().id, 4 * kBar, 8 * kBar, s);
        std::printf("planted 3, product: %s\n", r.text.c_str());
        if (!lineHolds(r.text, 2, 4).empty()) return "the product counts the kept notes and should say met: " + r.text;
        if (!lineHolds("Lead: 4 onsets before, 4 now; 1.00 notes per bar (asked 2-4): not met", 2, 4).empty()) ++rejected;
    }
    if (rejected != 3) return "only " + std::to_string(rejected) + " of 3 planted faults rejected";
    std::printf("steering_per_bar_check planted: OK (3 rejected)\n");
    return {};
}
}  // namespace

MG_TEST_MAIN_ARGS(steering_per_bar_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    std::string failure = "unknown case '" + name + "'";
    if (name == "ac01") failure = ac01();
    else if (name == "ac01_unchanged") failure = unchanged();
    else if (name == "ac01_refusals") failure = refusals();
    else if (name == "ac01_planted") failure = planted();
    if (!failure.empty()) {
        std::fprintf(stderr, "steering_per_bar_check %s: %s\n", name.c_str(), failure.c_str());
        return 1;
    }
    std::printf("steering_per_bar_check %s: OK\n", name.c_str());
    return 0;
}
