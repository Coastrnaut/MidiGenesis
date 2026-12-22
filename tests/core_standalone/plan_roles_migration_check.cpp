// MG-3049: a plan's harmonic map and its choir chord role are kept through the plan-to-MGL migration (round-1 song
// plan JSON -> MGL 1, mgl::migrateJson), the load and the compile. One shared rule judges a migrated document against
// its plan, and four planted documents that lose either (harmony dropped, chords reordered, instrument dropped, role
// changed) must be rejected by it. Contract: specs/3049-mg-3049-cap-arrangement-structure-plan-roles-eng/contracts/
// plan-roles-migration.md. Offline and deterministic; no provider.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/theory/theory.h"

using namespace mg;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}

std::vector<std::string> words(const std::string& s) {
    std::istringstream in(s);
    std::vector<std::string> out;
    for (std::string w; in >> w;) out.push_back(w);
    return out;
}

// The shared rule (contract items 1-4): every loss of the plan's harmonic map or track roles and instruments.
std::vector<std::string> losses(const ai::SongPlan& plan, const mgl::Document& doc, const Composition* song) {
    std::vector<std::string> out;
    if (doc.sections.size() != plan.sections.size()) out.push_back("section count " + std::to_string(doc.sections.size()));
    for (std::size_t i = 0; i < plan.sections.size() && i < doc.sections.size(); ++i) {
        const auto& ps = plan.sections[i];
        const auto& ds = doc.sections[i];
        const auto want = words(ps.harmony);
        if (want.empty()) {
            if (ds.harmony) out.push_back("section " + ps.label + ": harmony invented");
            continue;
        }
        if (!ds.harmony) {
            out.push_back("section " + ps.label + ": harmony lost");
            continue;
        }
        const mgl::HarmonyStmt* h = nullptr;
        for (const auto& x : doc.harmonies)
            if (x.name == *ds.harmony) h = &x;
        if (!h) {
            out.push_back("section " + ps.label + ": harmony " + *ds.harmony + " missing");
            continue;
        }
        if (h->bars.size() != want.size()) {
            out.push_back("section " + ps.label + ": " + std::to_string(h->bars.size()) + " bars, plan has " + std::to_string(want.size()));
            continue;
        }
        for (std::size_t b = 0; b < want.size(); ++b)
            if (h->bars[b].isGroup() || h->bars[b].chords != std::vector<std::string>{want[b]})
                out.push_back("section " + ps.label + ": bar " + std::to_string(b + 1) + " is not " + want[b]);
    }
    if (doc.tracks.size() != plan.tracks.size()) out.push_back("track count " + std::to_string(doc.tracks.size()));
    for (std::size_t k = 0; k < plan.tracks.size() && k < doc.tracks.size(); ++k) {
        const auto& pt = plan.tracks[k];
        const auto& dt = doc.tracks[k];
        const std::string where = "track " + std::to_string(k) + " (" + roleName(pt.role) + ")";
        if (!dt.role || !roleFromName(*dt.role).ok() || roleFromName(*dt.role).value() != pt.role) out.push_back(where + ": role lost");
        if (!pt.instrument.empty() && dt.instrument.value_or("") != pt.instrument) out.push_back(where + ": instrument lost");
    }
    if (song) {
        for (const auto& pt : plan.tracks) {
            if (pt.role != TrackRole::Chords || pt.instrument.empty()) continue;
            auto inst = theory::findInstrument(pt.instrument);
            const Track* t = song->findTrackByRole(TrackRole::Chords);
            if (!inst.ok() || !t || t->program != inst.value().program)
                out.push_back("chords track does not play " + pt.instrument + (t ? " (program " + std::to_string(t->program) + ")" : " (no chords track)"));
        }
    }
    return out;
}

struct Run {
    std::optional<mgl::Document> doc;
    std::optional<Composition> song;
    std::vector<mgl::Diagnostic> diagnostics;
};
Run load(const Json& migrated) {
    Run r;
    auto doc = mgl::fromJson(migrated);
    r.diagnostics = doc.diagnostics;
    if (!doc.ok()) return r;
    r.doc = *doc.document;
    mgl::CompileOptions opt;
    opt.seed = 3;
    auto res = mgl::compile(*doc.document, opt);
    if (res.ok()) r.song = *res.composition;
    else r.diagnostics.insert(r.diagnostics.end(), res.diagnostics.begin(), res.diagnostics.end());
    return r;
}
std::vector<std::string> judge(const ai::SongPlan& plan, const Json& migrated) {
    const Run r = load(migrated);
    if (!r.doc) return {"document does not load" + (r.diagnostics.empty() ? std::string() : ": " + r.diagnostics.front().message)};
    auto out = losses(plan, *r.doc, r.song ? &*r.song : nullptr);
    if (!r.song) out.push_back("document does not compile" + (r.diagnostics.empty() ? std::string() : ": " + r.diagnostics.front().message));
    return out;
}
int chordsIndex(const ai::SongPlan& p) {
    for (std::size_t k = 0; k < p.tracks.size(); ++k)
        if (p.tracks[k].role == TrackRole::Chords) return static_cast<int>(k);
    return -1;
}
}  // namespace

MG_TEST_MAIN(plan_roles_migration_check) {
    auto c = ai::compilePrompt("slow hymn with choir chords");
    c.newBrief = true;  // as generate --prompt reads it (MG-3321)
    auto planned = ai::planFromConstraints(c, 3);
    check(planned.ok(), "the planner plans the brief");
    if (!planned.ok()) return 1;
    ai::SongPlan plan = planned.value();
    const int ci = chordsIndex(plan);
    check(ci >= 0 && plan.tracks[static_cast<std::size_t>(ci)].instrument == "choir", "the plan has a choir chords track");
    check(plan.sections.size() >= 2, "the plan has at least two sections");
    if (ci < 0 || plan.sections.size() < 2) return 1;
    // the planted harmonic map: secondary dominant, borrowed chord, seventh; chord symbols with extra spaces; the rest none
    plan.sections[0].harmony = "I V/V bVII ii7";
    plan.sections[1].harmony = "  Am  F C   G ";
    plan.tracks[0].notes = "free notes text";  // edge case: the dropped-field note, the role still kept

    // US1 + US2: the real migration keeps both
    const Json planJson = ai::planToJson(plan);
    auto mig = mgl::migrateJson(planJson);
    check(mig.ok(), "the plan migrates");
    if (!mig.ok()) return 1;
    bool notesNote = false;
    for (const auto& d : mig.diagnostics) notesNote = notesNote || (d.code == "mgl.migrate.dropped_field" && d.path.find("/notes") != std::string::npos);
    check(notesNote, "the dropped notes field is noted");
    const auto real = judge(plan, *mig.json);
    for (const auto& l : real) std::printf("loss: %s\n", l.c_str());
    check(real.empty(), "harmonic map and choir chord role kept after migration");

    // an unreadable harmonic map item refuses the migration and names it
    {
        ai::SongPlan bad = plan;
        bad.sections[0].harmony = "I zz";
        auto m = mgl::migrateJson(ai::planToJson(bad));
        bool named = false;
        for (const auto& d : m.diagnostics) named = named || d.message.find("'zz'") != std::string::npos;
        check(!m.ok() && named, "an unreadable chord refuses the migration and is named");
    }
    // two chords tracks keep their own roles and instruments
    {
        ai::SongPlan two = plan;
        ai::TrackPlan piano = two.tracks[static_cast<std::size_t>(ci)];
        piano.instrument = "piano";
        two.tracks.push_back(piano);
        auto m = mgl::migrateJson(ai::planToJson(two));
        check(m.ok(), "a plan with two chords tracks migrates");
        if (m.ok()) {
            auto doc = mgl::fromJson(*m.json);
            check(doc.ok() && losses(two, *doc.document, nullptr).empty(), "both chords tracks keep role and instrument");
        }
    }

    // US3: planted runs that lose either are rejected by the same rule
    {
        const Json base = *mig.json;
        const std::size_t k = static_cast<std::size_t>(ci);
        struct Planted {
            const char* name;
            Json doc;
        };
        std::vector<Planted> planted;
        {
            Json j = base;
            j["sections"].mutArray()[0].mutObject().erase("harmony");
            planted.push_back({"harmony dropped", j});
        }
        {
            Json j = base;
            auto& bars = j["harmonies"].mutArray()[0]["bars"].mutArray();
            std::reverse(bars.begin(), bars.end());
            planted.push_back({"chords reordered", j});
        }
        {
            Json j = base;
            j["tracks"].mutArray()[k].mutObject().erase("instrument");
            planted.push_back({"instrument dropped", j});
        }
        {
            Json j = base;
            j["tracks"].mutArray()[k]["role"] = Json("pad");
            planted.push_back({"role changed", j});
        }
        for (const auto& p : planted) {
            const auto l = judge(plan, p.doc);
            check(!l.empty(), std::string("planted ") + p.name + " is rejected");
            std::printf("planted %s: %s%s\n", p.name, l.empty() ? "NOT caught" : "caught: ", l.empty() ? "" : l.front().c_str());
        }
    }

    if (g_fail) return 1;
    std::printf("plan_roles_migration_check: OK\n");
    return 0;
}
