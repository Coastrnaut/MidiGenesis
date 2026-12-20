// MG-2122 Qt-free check: the evolve search guards against degenerate bass (CTest
// backlog.cap_0505.ac01_guard_evolve_search_against_degenera). Contract:
// specs/2122-mg-2122-generation-engines-system-guard/contracts/bass-guard.md. Links mg_mcp (and through it mg_core).
// Steps: the bass guard table; planted core cases (one-pitch collapse, thinned region, healthy, pedal, empty, short,
// lead ignored); a guarded evolve.search with a bass gene (every stored winner keeps at least half its bass notes,
// counted independently); and the planted report where the bass guard step is skipped (guards off with a pedal-only
// gene), which the independent audit must refuse. No provider, no network.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/evolution/melody_guards.h"
#include "midigenesis/mcp/workspace.h"

namespace {

namespace evo = mg::evo;
using mg::Json;
using mg::JsonArray;
using mgtest::args;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

bool has(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}

// One bass (or lead) track, one note per pitch, a quarter note apart.
mg::Composition line(mg::TrackRole role, const std::vector<int>& pitches) {
    mg::Composition c;
    mg::Track t;
    t.name = "LINE";
    t.role = role;
    mg::Tick at = 0;
    for (int p : pitches) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = at;
        n.duration = 480;
        n.pitch = p;
        t.notes.push_back(n);
        at += 480;
    }
    t.id = c.allocateId();
    c.tracks.push_back(t);
    return c;
}

std::vector<evo::GuardRegion> whole() { return {{0, 0, 480 * 64, "LINE"}}; }

void stepTable() {
    const auto& b = evo::defaultBassGuardBands();
    check(std::string(evo::kBassGuardsVersion) == "mg.bass_guards.v1", "bass guard version");
    check(b.size() == 2 && b[0].id == "bass_collapse" && b[0].level == evo::GuardLevel::Alarm && b[1].id == "bass_note_floor" &&
              b[1].level == evo::GuardLevel::Reject && b[1].bound == 0.5 && !b[0].ceiling && !b[1].ceiling,
          "two bands: bass_collapse alarm, bass_note_floor reject at 0.5");
    for (const auto& x : b) check(!x.source.empty(), "band " + x.id + " has a source");
    check(evo::defaultGuardBands().size() == 5 && std::string(evo::kMelodyGuardsVersion) == "mg.melody_guards.v1", "melody table unchanged");
}

void stepCore() {
    const std::vector<int> walk = {36, 40, 43, 45, 41, 45, 48, 45, 43, 47, 50, 47, 38, 41, 45, 43};
    const auto before = line(mg::TrackRole::Bass, walk);
    // one-pitch collapse, all 16 notes kept: alarm only
    const auto flat = line(mg::TrackRole::Bass, std::vector<int>(16, 36));
    auto r1 = evo::checkBassRegionGuards(flat, before, whole());
    check(r1.passed && r1.alarmCodes() == std::vector<std::string>{"evolve.guard_alarm.bass_collapse"}, "one-pitch collapse: alarm only");
    // thinned: 4 of 16 notes: reject then alarm
    const auto thin = line(mg::TrackRole::Bass, {36, 43, 41, 38});
    auto r2 = evo::checkBassRegionGuards(thin, before, whole());
    check(!r2.passed && r2.codes() == std::vector<std::string>{"evolve.guard.bass_note_ratio", "evolve.guard_alarm.bass_collapse"},
          "thinned to 4 of 16: reject evolve.guard.bass_note_ratio and alarm bass_collapse");
    check(!r2.findings.empty() && r2.findings[0].value == 0.25 && r2.findings[0].scope == "LINE", "ratio 0.25 on the region label");
    // exactly half: no finding
    const auto half = line(mg::TrackRole::Bass, {36, 40, 43, 45, 41, 45, 48, 45});
    check(evo::checkBassRegionGuards(half, before, whole()).findings.empty(), "8 of 16 notes on several pitches: no finding");
    // healthy regeneration
    std::vector<int> other(walk.rbegin(), walk.rend());
    check(evo::checkBassRegionGuards(line(mg::TrackRole::Bass, other), before, whole()).findings.empty(), "healthy regeneration: no finding");
    // pedal bass that was already one pitch
    const auto pedal = line(mg::TrackRole::Bass, std::vector<int>(16, 38));
    check(evo::checkBassRegionGuards(flat, pedal, whole()).findings.empty(), "pedal stays a pedal: no collapse");
    // empty before
    mg::Composition empty = before;
    empty.tracks[0].notes.clear();
    check(evo::checkBassRegionGuards(flat, empty, whole()).findings.empty(), "region empty before: no finding");
    // short fill: 3 notes of one pitch from 4 (ratio 0.75): too short for the one-pitch rule
    const auto four = line(mg::TrackRole::Bass, {36, 40, 43, 45});
    check(evo::checkBassRegionGuards(line(mg::TrackRole::Bass, {36, 36, 36}), four, whole()).findings.empty(), "short fill: no finding");
    // lead track: never checked by the bass guard
    check(evo::checkBassRegionGuards(line(mg::TrackRole::Lead, {60}), line(mg::TrackRole::Lead, walk), whole()).findings.empty(),
          "lead track ignored");
    // chords: lowest note per onset is the bass line
    mg::Composition chords = before;
    for (std::size_t i = 0; i < walk.size(); ++i) {
        mg::Note n = chords.tracks[0].notes[i];
        n.id = chords.allocateId();
        n.pitch += 12;
        chords.tracks[0].notes.push_back(n);
    }
    chords.tracks[0].sortEvents();
    check(evo::bassRegionLine(chords.tracks[0], 0, 480 * 64).size() == 16 && evo::bassRegionLine(chords.tracks[0], 0, 480 * 64)[0].pitch == 36,
          "bass line takes the lowest note per onset");
    std::printf("core: collapse alarm, thinned reject+alarm (ratio %.2f), half/healthy/pedal/empty/short/lead clean\n",
                r2.findings.empty() ? -1.0 : r2.findings[0].value);
}

// ---------------- evolve.search ----------------
const char* kDuo = R"(MGL 1
COMPOSITION "Bass guard study"
TEMPO 112
KEY D_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | VI | III | VII }
TRACK BASS { ROLE bass; ENGINE bass_walking; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

constexpr std::chrono::milliseconds kBudget = std::chrono::minutes(10);

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

evo::GuardRegion bassRegion(const mg::Composition& c) {
    evo::GuardRegion r;
    for (std::size_t k = 0; k < c.tracks.size(); ++k)
        if (c.tracks[k].name == "BASS") r.track = k;
    for (const auto& s : c.sections)
        if (s.label == "B") {
            r.from = c.timeMap.barToTick(s.startBar);
            r.to = c.timeMap.barToTick(s.startBar + s.bars);
        }
    r.label = "BASS B";
    return r;
}

struct Audit {
    int stored = 0;
    int belowHalf = 0;        // stored winners keeping under half the bass notes
    int unflaggedCollapse = 0;  // stored winners whose bass collapsed without the alarm in their report entry
    int bassRejects = 0, bassAlarms = 0;
};

// The independent audit of an evolve.search response: recounts the stored candidates' bass region against the base.
Audit audit(mgtest::McpWorkspaceFixture& f, const mgtest::McpWorkspaceFixture::Opened& o, const mg::Composition& base, const Json& resp) {
    Audit a;
    const auto reg = bassRegion(base);
    for (const auto& ind : resp["individuals"].asArray()) {
        if (ind["rejected"].asString() == "evolve.guard.bass_note_ratio") ++a.bassRejects;
        for (const auto& al : ind["guard_alarms"].asArray())
            if (al.asString() == "evolve.guard_alarm.bass_collapse") ++a.bassAlarms;
    }
    for (const auto& s : resp["stored"].asArray()) {
        auto* sess = f.ws()->session(o.session);
        if (!sess) continue;
        auto it = sess->candidates.find(s["candidate_id"].asString());
        if (it == sess->candidates.end()) continue;
        ++a.stored;
        const auto& score = it->second.project.score;
        const auto m = evo::measureBassRegion(score.tracks[reg.track], base.tracks[reg.track], reg.from, reg.to);
        if (m.ratio && *m.ratio < 0.5) ++a.belowHalf;
        const bool collapsed = (m.ratio && *m.ratio < 0.5) || (m.after >= evo::kMinBassCollapseNotes && m.distinctAfter == 1 && m.distinctBefore >= 2);
        bool flagged = false;
        for (const auto& ind : resp["individuals"].asArray())
            if (ind["id"].asString() == s["individual"].asString())
                for (const auto& al : ind["guard_alarms"].asArray()) flagged = flagged || al.asString() == "evolve.guard_alarm.bass_collapse";
        if (collapsed && !flagged) ++a.unflaggedCollapse;
        std::printf("  stored %s: bass B %zu of %zu notes, %zu pitch(es) (was %zu)%s\n", s["individual"].asString().c_str(), m.after, m.before,
                    m.distinctAfter, m.distinctBefore, flagged ? ", alarm" : "");
    }
    return a;
}

Json searchArgs(const mgtest::McpWorkspaceFixture::Opened& o, JsonArray strategies, bool guards, int keep) {
    Json a = target(o);
    a["base_revision"] = Json(o.revision);
    a["genes"] = Json(JsonArray{args({{"track", Json("BASS")}, {"section", Json("B")}, {"strategies", Json(std::move(strategies))}})});
    a["objectives"] = Json(JsonArray{args({{"metric", Json("melody.stepwise_ratio")}, {"sense", Json("more")}})});
    a["population"] = Json(6);
    a["generations"] = Json(2);
    a["max_evaluations"] = Json(18);
    a["keep"] = Json(keep);
    a["seed"] = Json(5);
    a["guards"] = Json(guards);
    return a;
}

void stepSearch() {
    // guarded search: a pedal bass and a walking bass compete for BASS B
    {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        f.setToolBudget(kBudget);
        const auto o = f.open("duo.mgl");
        const mg::Composition base = f.ws()->session(o.session)->open.at(o.project).project.score;
        auto r = f.call("evolve.search", searchArgs(o, JsonArray{Json("bass_pedal"), Json("bass_walking")}, true, 3));
        check(!r.isError, "guarded search ok: " + r.text);
        if (!r.isError) {
            check(r.structured["guards"]["note"].asString().find("evolve.guard_alarm.bass_collapse") != std::string::npos &&
                      r.structured["guards"]["bands"].size() == 5 && r.structured["guards"]["version"].asString() == "mg.melody_guards.v1",
                  "guards block: five melody bands, note names the bass guard");
            const auto a = audit(f, o, base, r.structured);
            check(a.stored >= 1, "guarded search stores a winner");
            check(a.belowHalf == 0, "every stored winner keeps at least half its bass notes (independent recount)");
            check(a.unflaggedCollapse == 0, "every stored collapse carries evolve.guard_alarm.bass_collapse");
            check(a.bassRejects + a.bassAlarms >= 1, "the pedal bass is caught by the bass guard (reject or alarm)");
            std::printf("guarded search: %d stored, %d bass rejects, %d collapse alarms\n", a.stored, a.bassRejects, a.bassAlarms);
        }
    }
    // planted report: the bass guard step is skipped (guards off, pedal only), so the audit must refuse its winner
    {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        f.setToolBudget(kBudget);
        const auto o = f.open("duo.mgl");
        const mg::Composition base = f.ws()->session(o.session)->open.at(o.project).project.score;
        auto r = f.call("evolve.search", searchArgs(o, JsonArray{Json("bass_pedal")}, false, 1));
        check(!r.isError, "planted (guards off) search ok: " + r.text);
        if (!r.isError) {
            const auto a = audit(f, o, base, r.structured);
            check(a.stored == 1 && (a.belowHalf + a.unflaggedCollapse) >= 1,
                  "planted skipped step: the audit refuses the winner (below half or collapse without the alarm)");
            check(a.bassRejects == 0 && a.bassAlarms == 0, "planted skipped step: no bass finding in the report");
            std::printf("planted skipped step: %d below half, %d unflagged collapse -> refused\n", a.belowHalf, a.unflaggedCollapse);
        }
    }
}

}  // namespace

MG_TEST_MAIN(bass_guard_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    stepTable();
    stepCore();
    stepSearch();
    if (failures) {
        std::printf("bass_guard_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("bass_guard_check: OK\n");
    return 0;
}
