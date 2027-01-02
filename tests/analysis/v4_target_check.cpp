// MG-3715: the graded CHART (decision 271, CHART v2 definition) and the v4 pass check on planted songs: the rules file,
// term shapes and the 0.5 floor, family averaging, two synthetic genres with a character gate in one only, every gate
// reason with its in-limit twin, and each located fault family with its exemption. Qt-free.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/analysis/v4_target.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
namespace tg = mg::analysis::target;

#define TG_CHECK(x)                                                                         \
    do {                                                                                    \
        if (!(x)) {                                                                         \
            std::printf("v4_target_check: FAIL %s (line %d)\n", #x, __LINE__);              \
            return 1;                                                                       \
        }                                                                                   \
    } while (0)

namespace {

constexpr Tick kBar = 1920, kQ = 480, kS = 120;

Note note(StableId id, Tick start, Tick dur, int pitch, int vel = 90) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

Track track(StableId id, const std::string& name, TrackRole role, int channel, int program) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.channel = channel;
    t.program = program;
    return t;
}

ChordEvent chord(Tick start, const std::string& symbol, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = kBar;
    c.symbol = symbol;
    c.root = pcs.front();
    c.pitchClasses = std::move(pcs);
    return c;
}

// Eight bars over C7: bass on beats 1 and 3, keys E4+G4 halves, guitar Bb4 halves, a kick on every beat.
tg::SongInput baseSong() {
    tg::SongInput s;
    s.kind = "midi";
    s.sha256 = "planted";
    Composition& c = s.song;
    Track bass = track(1, "bass", TrackRole::Bass, 0, 33), keys = track(2, "keys", TrackRole::Piano, 1, 4),
          gtr = track(3, "gtr", TrackRole::Guitar, 2, 27), drums = track(4, "drums", TrackRole::Drums, 9, 0);
    StableId id = 100;
    for (int bar = 0; bar < 8; ++bar) {
        const Tick b = bar * kBar;
        bass.notes.push_back(note(++id, b, kQ, 36 + (bar % 2) * 7));
        bass.notes.push_back(note(++id, b + 2 * kQ, kQ, 43));
        for (Tick h : {Tick(0), 2 * kQ}) {
            keys.notes.push_back(note(++id, b + h, 2 * kQ, 64));
            keys.notes.push_back(note(++id, b + h, 2 * kQ, 67 + (bar % 3 == 0 ? 0 : 0)));
            gtr.notes.push_back(note(++id, b + h, 2 * kQ, 70 - (bar % 2) * 3));
        }
        for (int k = 0; k < 4; ++k) drums.notes.push_back(note(++id, b + k * kQ, kS, 36));
        s.chords.push_back(chord(b, "C7", {0, 4, 7, 10}));
        s.chordTrack.push_back("1:CHORDS 1-8 C7");
    }
    c.tracks = {bass, keys, gtr, drums};
    c.chords = s.chords;
    Section sec;
    sec.label = "A";
    sec.startBar = 0;
    sec.bars = 8;
    c.sections = {sec};
    s.sections = {{"A", 0, 8}};
    return s;
}

std::string rulesText(const Json& terms, const Json& extra = Json::object(), const std::string& genre = "synth-a") {
    Json j = Json::object();
    j["schema"] = tg::kRulesSchema;
    j["id"] = "planted-" + genre;
    j["version"] = "1";
    j["genre"] = genre;
    j["provenance"] = "synthetic planted test values";
    j["threshold"] = 0.9;
    j["terms"] = terms;
    for (const auto& [k, v] : extra.asObject()) j[k] = v;
    return j.dump();
}

Json term(const std::string& metric, const std::string& family, const std::string& side, double p5, double p25, double p75, double p95,
          const std::string& role = "graded") {
    Json t = Json::object();
    t["metric"] = metric;
    t["family"] = family;
    t["side"] = side;
    t["role"] = role;
    t["p5"] = p5;
    t["p95"] = p95;
    if (role == "graded") t["p25"] = p25, t["p75"] = p75;
    return t;
}

Json arr(std::initializer_list<Json> items) {
    Json a = Json::array();
    for (const auto& i : items) a.push(i);
    return a;
}

tg::Rules rules(const Json& terms, const Json& extra = Json::object(), const std::string& genre = "synth-a") {
    auto r = tg::parseRules(rulesText(terms, extra, genre));
    if (!r) std::printf("rules refused: %s\n", r.error().message.c_str());
    return r.value();
}

// The known metric values of the base song, in id order.
std::vector<std::pair<std::string, double>> known(const tg::SongInput& s) {
    std::vector<std::pair<std::string, double>> v;
    for (const auto& [id, m] : tg::metricValues(s.song))
        if (!m.unknown && std::isfinite(m.value) && id.find("velocity") == std::string::npos && id.find("loudness") == std::string::npos)
            v.push_back({id, m.value});
    return v;
}

// A lower-side term scoring exactly `score` (0 < score < 1) at value v, or 1 when score >= 1.
Json lowerAt(const std::string& metric, const std::string& family, double v, double score) {
    if (score >= 1) return term(metric, family, "lower", v - 2, v - 1.5, v - 1, v + 1);
    const double span = 1.0;  // p75 - p5
    const double p5 = v - score * span;
    return term(metric, family, "lower", p5, p5 + 0.1, p5 + span, p5 + span + 1);
}

bool hasReason(const Json& song, const std::string& reason) {
    for (const auto& r : song["reasons"].asArray())
        if (r.asString() == reason) return true;
    return false;
}

bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

std::string gateStatus(const Json& gate, const std::string& reason) {
    for (const auto& g : gate.asArray())
        if (g["reason"].asString() == reason) return g["status"].asString();
    return "";
}

int rulesCase() {
    const Json ok = arr({term("m.a", "groove_lock", "lower", 0, 1, 2, 3)});
    TG_CHECK(tg::parseRules(rulesText(ok)));
    auto refused = [](const std::string& text) {
        auto r = tg::parseRules(text);
        return !r && r.error().code == "target.rules.invalid";
    };
    TG_CHECK(refused("[]"));
    TG_CHECK(refused(rulesText(arr({term("m.a", "no_family", "lower", 0, 1, 2, 3)}))));
    TG_CHECK(refused(rulesText(arr({term("m.a", "groove_lock", "sideways", 0, 1, 2, 3)}))));
    TG_CHECK(refused(rulesText(arr({term("note.velocity_mean", "groove_lock", "lower", 0, 1, 2, 3)}))));  // decision 242
    TG_CHECK(refused(rulesText(arr({term("m.a", "groove_lock", "lower", 0, 2, 1, 3)}))));                 // order
    TG_CHECK(refused(rulesText(arr({term("m.a", "groove_lock", "lower", 1, 1, 1, 3)}))));                 // empty span
    TG_CHECK(refused(rulesText(arr({term("m.a", "groove_lock", "lower", 0, 0, 0, 3, "gate")}))));         // gate only
    TG_CHECK(refused(rulesText(arr({term("m.a", "groove_lock", "lower", 0, 1, 2, 3), term("m.a", "energy_arc", "upper", 0, 1, 2, 3)}))));
    Json g = term("m.a", "groove_lock", "lower", 0, 0, 0, 3, "gate");
    g.mutObject().erase("p25");
    g.mutObject().erase("p75");
    TG_CHECK(refused(rulesText(arr({g}))));  // no graded term at all
    Json extra = Json::object();
    extra["aliases"] = Json(JsonObject{{"funk", Json("other")}});
    TG_CHECK(refused(rulesText(ok, extra)));
    extra = Json::object();
    extra["definition_sha256"] = std::string(64, '0');
    TG_CHECK(refused(rulesText(ok, extra)));
    extra = Json::object();
    extra["surprise"] = 1;
    TG_CHECK(refused(rulesText(ok, extra)));
    Json clustered = term("m.a", "groove_lock", "lower", 0, 1, 2, 3);
    clustered["stands_for"] = arr({Json("m.b")});
    TG_CHECK(tg::parseRules(rulesText(arr({clustered}))));
    TG_CHECK(refused(rulesText(arr({clustered, term("m.b", "groove_lock", "lower", 0, 1, 2, 3)}))));
    extra = Json::object();
    extra["fault_families"] = Json(JsonObject{{"clash", Json(JsonObject{{"bogus", Json(1)}})}});
    TG_CHECK(refused(rulesText(ok, extra)));
    {  // amendment 3: a removed term is listed and never scored
        Json rm = Json::object();
        rm["metric"] = "m.gone";
        rm["family"] = "energy_arc";
        rm["side"] = "lower";
        rm["role"] = "removed";
        const auto r = tg::parseRules(rulesText(arr({term("m.a", "groove_lock", "lower", 0, 1, 2, 3), rm})));
        TG_CHECK(r && r.value().removed.size() == 1 && r.value().terms.size() == 1);
        TG_CHECK(refused(rulesText(arr({rm}))));  // a removed term is not a graded term
        TG_CHECK(refused(rulesText(arr({term("m.gone", "groove_lock", "lower", 0, 1, 2, 3), rm}))));  // still unique
        const auto s = baseSong();
        const auto k = known(s);
        rm["metric"] = k[1].first;
        const Json song = tg::scoreTarget(s, rules(arr({lowerAt(k[0].first, "groove_lock", k[0].second, 1), rm})), {})["song"];
        TG_CHECK(song["removed_terms"].size() == 1 && song["removed_terms"].asArray()[0].asString() == k[1].first);
        TG_CHECK(song["terms"].size() == 1 && song["families_scored"].asInt() == 1);
    }
    return 0;
}

int termShapesCase() {
    tg::Term lo;
    lo.p5 = 1, lo.p25 = 2, lo.p75 = 3, lo.p95 = 4;
    TG_CHECK(tg::termScore(lo, 0.5) == 0.0 && tg::termScore(lo, 1) == 0.0);
    TG_CHECK(near(tg::termScore(lo, 2), 0.5));
    TG_CHECK(tg::termScore(lo, 3) == 1.0 && tg::termScore(lo, 4) == 1.0 && tg::termScore(lo, 100) == 1.0);  // no credit past P75
    tg::Term up = lo;
    up.upper = true;
    TG_CHECK(tg::termScore(up, 4) == 0.0 && tg::termScore(up, 9) == 0.0);
    TG_CHECK(near(tg::termScore(up, 3), 0.5));
    TG_CHECK(tg::termScore(up, 2) == 1.0 && tg::termScore(up, -50) == 1.0);  // no credit past P25
    TG_CHECK(tg::gradedScore(lo, 1.9) == 0.0);  // 0.45 counts as 0
    TG_CHECK(near(tg::gradedScore(lo, 2), 0.5));
    TG_CHECK(near(tg::gradedScore(lo, 2.5), 0.75));
    return 0;
}

int familiesCase() {
    const auto s = baseSong();
    const auto k = known(s);
    TG_CHECK(k.size() >= 3);
    // groove_lock: 1 and 0.6 -> 0.8; energy_arc: 1; form_contrast: an unknown metric only -> left out. GRADED 0.9.
    const Json terms = arr({lowerAt(k[0].first, "groove_lock", k[0].second, 1), lowerAt(k[1].first, "groove_lock", k[1].second, 0.6),
                            lowerAt(k[2].first, "energy_arc", k[2].second, 1), term("no.such.metric", "form_contrast", "lower", 0, 1, 2, 3)});
    Json report = tg::scoreTarget(s, rules(terms), {});
    const Json& song = report["song"];
    TG_CHECK(near(song["graded"].asDouble(), 0.9));
    TG_CHECK(near(song["chart"].asDouble(), 0.9));
    TG_CHECK(song["families_scored"].asInt() == 2);
    for (const auto& f : song["families"].asArray()) {
        const std::string name = f["family"].asString(), status = f["status"].asString();
        if (name == "groove_lock") TG_CHECK(status == "scored" && near(f["score"].asDouble(), 0.8));
        else if (name == "energy_arc") TG_CHECK(status == "scored" && near(f["score"].asDouble(), 1.0));
        else if (name == "form_contrast") TG_CHECK(status == "unknown");
        else TG_CHECK(status == "dropped");
    }
    // A term under 0.5 counts as 0: groove_lock becomes (1 + 0) / 2.
    const Json floor = arr({lowerAt(k[0].first, "groove_lock", k[0].second, 1), lowerAt(k[1].first, "groove_lock", k[1].second, 0.4)});
    TG_CHECK(near(tg::scoreTarget(s, rules(floor), {})["song"]["chart"].asDouble(), 0.5));
    // Families weigh equally whatever their size: groove_lock (1) and energy_arc ((0.6 + 0.6) / 2) -> 0.8.
    const Json eq = arr({lowerAt(k[0].first, "groove_lock", k[0].second, 1), lowerAt(k[1].first, "energy_arc", k[1].second, 0.6),
                         lowerAt(k[2].first, "energy_arc", k[2].second, 0.6)});
    TG_CHECK(near(tg::scoreTarget(s, rules(eq), {})["song"]["chart"].asDouble(), 0.8));
    return 0;
}

// MG-3718: check inputs with a measured hook (the guitar's first note), so the hook gate is measured, not failed as
// "hook not measured".
tg::CheckInputs hooked(const tg::SongInput& s) {
    tg::CheckInputs in;
    for (const auto& t : s.song.tracks)
        if (t.name == "gtr") in.hookNotes = std::vector<chart::PositionNote>{{t.name, t.notes[0].start, t.notes[0].duration, t.notes[0].pitch, ""}};
    in.hookSource = "plan";
    return in;
}

int thresholdCase() {
    const auto s = baseSong();
    const auto k = known(s);
    const Json terms = arr({lowerAt(k[0].first, "groove_lock", k[0].second, 0.7)});
    const double chart = tg::scoreTarget(s, rules(terms), {})["song"]["chart"].asDouble();
    Json at = Json::object();
    at["threshold"] = chart;
    TG_CHECK(tg::scoreTarget(s, rules(terms, at), {})["verdict"].asString() == "PASS");  // CHART == threshold passes
    at["threshold"] = std::nextafter(chart, 1.0);
    TG_CHECK(tg::scoreTarget(s, rules(terms, at), {})["verdict"].asString() == "FAIL");
    TG_CHECK(tg::scoreTarget(s, rules(terms), {})["verdict"].asString() == "FAIL");  // 0.7 < 0.9
    const Json full = arr({lowerAt(k[0].first, "groove_lock", k[0].second, 1)});
    const Json pass = tg::checkTarget(s, s, rules(full), hooked(s));
    TG_CHECK(pass["verdict"].asString() == "PASS" && pass["v4"]["reasons"].size() == 0);
    TG_CHECK(pass.dump() == tg::checkTarget(s, s, rules(full), hooked(s)).dump());  // byte-identical
    return 0;
}

int genresCase() {
    const auto s = baseSong();
    const auto k = known(s);
    // Genre A grades k0 and k1; genre B grades k2 and keeps k0 as a genre-character gate whose band excludes the song.
    const Json a = arr({lowerAt(k[0].first, "groove_lock", k[0].second, 1), lowerAt(k[1].first, "hook_development", k[1].second, 1)});
    const Json b = arr({lowerAt(k[2].first, "energy_arc", k[2].second, 1),
                        term(k[0].first, "groove_lock", "lower", k[0].second + 1, 0, 0, k[0].second + 2, "gate")});
    Json aliases = Json::object();
    aliases["aliases"] = Json(JsonObject{{"funk", Json("synth-a")}});
    const auto ra = rules(a, aliases, "synth-a");
    const auto rb = rules(b, Json::object(), "synth-b");
    const Json sa = tg::scoreTarget(s, ra, {})["song"], sb = tg::scoreTarget(s, rb, {})["song"];
    TG_CHECK(near(sa["chart"].asDouble(), 1.0) && sa["reasons"].size() == 0);
    // Amendment 3: one song outside a character band is reported (gate_term "reported"), never zeroed.
    TG_CHECK(near(sb["chart"].asDouble(), 1.0) && !hasReason(sb, "gate_term"));
    TG_CHECK(gateStatus(sb["gate"], "gate_term") == "reported");
    TG_CHECK(gateStatus(sa["gate"], "gate_term") == "not_measured");  // genre A has no character gate
    // The same gate term inside its band passes.
    const Json bIn = arr({lowerAt(k[2].first, "energy_arc", k[2].second, 1),
                          term(k[0].first, "groove_lock", "lower", k[0].second - 1, 0, 0, k[0].second + 2, "gate")});
    TG_CHECK(near(tg::scoreTarget(s, rules(bIn, Json::object(), "synth-b"), {})["song"]["chart"].asDouble(), 1.0));
    // Genre names resolve through the file's aliases only.
    TG_CHECK(tg::resolveGenre(ra, "funk").value() == "synth-a");
    TG_CHECK(tg::resolveGenre(ra, "synth-a").value() == "synth-a");
    auto mismatch = tg::resolveGenre(rb, "funk");
    TG_CHECK(!mismatch && mismatch.error().code == "target.rules.genre_mismatch");
    return 0;
}

Json passingTerms(const tg::SongInput& s) {
    const auto k = known(s);
    return arr({lowerAt(k[0].first, "groove_lock", k[0].second - 100, 1)});  // far above P75: 1 for any nearby value
}

Json withFaults(std::initializer_list<const char*> families) {
    Json ff = Json::object();
    for (const char* f : families) ff[f] = Json::object();
    Json extra = Json::object();
    extra["fault_families"] = ff;
    extra["lanes"] = arr({Json(JsonObject{{"name", Json("keys")}, {"class", Json("comping")}}),
                          Json(JsonObject{{"name", Json("gtr")}, {"class", Json("comping")}}),
                          Json(JsonObject{{"name", Json("bass")}, {"class", Json("bass")}})});
    return extra;
}

Track& lane(tg::SongInput& s, const std::string& name) {
    for (auto& t : s.song.tracks)
        if (t.name == name) return t;
    return s.song.tracks.front();
}

// One planted gaming edit per gate reason gives CHART 0 with that reason; the in-limit twin does not.
int gateCase() {
    const auto v1 = baseSong();
    const auto r = rules(passingTerms(v1), withFaults({"range", "parse", "clash"}));
    auto reasonsOf = [&](const tg::SongInput& v4, const std::optional<tg::CheckInputs>& in = std::nullopt) {
        return tg::checkTarget(v1, v4, r, in ? *in : hooked(v1))["v4"];
    };
    auto only = [&](const Json& song, const std::string& reason) {
        return song["chart"].asDouble() == 0.0 && song["reasons"].size() == 1 && hasReason(song, reason);
    };
    {  // note_count
        auto v4 = v1;
        auto& n = lane(v4, "keys").notes;
        n.erase(n.begin(), n.begin() + 8);
        TG_CHECK(only(reasonsOf(v4), "note_count"));
        auto ok = v1;
        lane(ok, "keys").notes.pop_back();  // 31 of 32: within 15% + 1
        TG_CHECK(!hasReason(reasonsOf(ok), "note_count"));
    }
    {  // register
        auto v4 = v1;
        for (auto& n : lane(v4, "gtr").notes) n.pitch += 7;
        TG_CHECK(hasReason(reasonsOf(v4), "register"));
        auto ok = v1;
        for (auto& n : lane(ok, "gtr").notes) n.pitch += 5;
        TG_CHECK(!hasReason(reasonsOf(ok), "register"));
    }
    {  // chord_track
        auto v4 = v1;
        v4.chordTrack[0] = "1:CHORDS 1-8 C9";
        TG_CHECK(only(reasonsOf(v4), "chord_track"));
    }
    {  // lanes
        auto v4 = v1;
        lane(v4, "gtr").program = 28;
        TG_CHECK(only(reasonsOf(v4), "lanes"));
    }
    {  // onset_shift: an eighth is a shift, a sixty-fourth is within the thirty-second tolerance
        auto v4 = v1;
        lane(v4, "bass").notes[2].start += kQ / 2;
        TG_CHECK(hasReason(reasonsOf(v4), "onset_shift"));
        auto ok = v1;
        lane(ok, "bass").notes[2].start += 30;
        TG_CHECK(reasonsOf(ok)["reasons"].size() == 0);
    }
    {  // velocity_only
        auto v4 = v1;
        lane(v4, "keys").notes[0].velocity = 120;
        TG_CHECK(only(reasonsOf(v4), "velocity_only"));
    }
    {  // fault_rise: a clashing B4 against the guitar's Bb4 over C7 (no dominant exemption for a major 7th)
        auto v4 = v1;
        lane(v4, "keys").notes.push_back(note(9001, 0, 2 * kQ, 71));
        TG_CHECK(hasReason(reasonsOf(v4), "fault_rise"));
    }
    {  // hook (MG-3687 record): a refused check breaks hook identity; a passing one does not
        tg::CheckInputs in;
        in.hook = Json::parse(R"({"schema":"mg.chart.lock-check/1","status":"refused","code":"chart.lock.occurrence_changed",)"
                              R"("changed":[{"logical_id":"h1","kind":"note","occurrence_id":"o1","lane":"keys","section":1}]})")
                      .value();
        TG_CHECK(tg::checkLockRecord(*in.hook));
        TG_CHECK(only(reasonsOf(v1, in), "hook"));
        in.hook = Json::parse(R"({"schema":"mg.chart.lock-check/1","status":"pass","code":"","changed":[]})").value();
        TG_CHECK(reasonsOf(v1, in)["reasons"].size() == 0);
        TG_CHECK(!tg::checkLockRecord(Json::parse(R"({"schema":"x"})").value()));
    }
    {  // gate_term is parent-relative (amendment 3), through editGates as the section 9 harness calls it
        auto moved = v1;  // a 5-semitone guitar move: no register reason, but pitch metrics change
        for (auto& n : lane(moved, "gtr").notes) n.pitch += 5;
        const auto a = tg::metricValues(v1.song), b = tg::metricValues(moved.song);
        std::string m;
        double va = 0, vb = 0;
        for (const auto& [id, x] : a) {
            const auto it = b.find(id);
            if (x.unknown || it == b.end() || it->second.unknown || !std::isfinite(x.value) || !std::isfinite(it->second.value)) continue;
            if (id.find("velocity") != std::string::npos || id.find("loudness") != std::string::npos) continue;
            if (std::fabs(x.value - it->second.value) > 1e-6) {
                m = id, va = x.value, vb = it->second.value;
                break;
            }
        }
        TG_CHECK(!m.empty());
        const bool down = vb < va;  // the child moves down: a lower-side band is crossed; up: an upper-side band
        const std::string sideName = down ? "lower" : "upper";
        auto withGate = [&](double bound) {
            const double p5 = down ? bound : bound - 1000, p95 = down ? bound + 1000 : bound;
            return rules(arr({passingTerms(v1).asArray()[0], term(m, "groove_lock", sideName, p5, 0, 0, p95, "gate")}));
        };
        auto status = [&](const tg::SongInput& parent, const tg::SongInput& child, const tg::Rules& rr) {
            return gateStatus(tg::editGates(parent, child, rr)["gate"], "gate_term");
        };
        // parent inside, child outside: zero
        const auto cross = withGate((va + vb) / 2);
        TG_CHECK(status(v1, moved, cross) == "fail");
        TG_CHECK(hasReason(tg::checkTarget(v1, moved, cross, {})["v4"], "gate_term"));
        // parent outside, child further out: zero
        const auto both = withGate(down ? va + 1 : va - 1);
        TG_CHECK(status(v1, moved, both) == "fail");
        // parent outside, child closer (the same pair reversed): allowed
        TG_CHECK(status(moved, v1, both) == "pass");
        // both inside: allowed; one song outside alone is reported, never zeroed
        TG_CHECK(status(v1, moved, withGate(down ? vb - 1 : vb + 1)) == "pass");
        const Json alone = tg::scoreTarget(moved, both, {})["song"];
        TG_CHECK(gateStatus(alone["gate"], "gate_term") == "reported" && alone["chart"].asDouble() > 0);
    }
    {  // the edit gates alone, as the section 9 harness calls them (parent, child)
        auto v4 = v1;
        for (auto& n : lane(v4, "gtr").notes) n.pitch += 7;
        const Json g = tg::editGates(v1, v4, r);
        TG_CHECK(g["zero"].asBool() && g["reasons"].size() == 1 && g["reasons"].asArray()[0].asString() == "register");
        TG_CHECK(!tg::editGates(v1, v1, r)["zero"].asBool());
    }
    {  // range and parse are song-level: they zero v1 as well
        auto v4 = v1;
        lane(v4, "bass").notes[0].pitch = 10;
        TG_CHECK(hasReason(reasonsOf(v4), "range"));
        auto p = v1;
        p.parseErrors.push_back("chart.read.bad@3");
        const Json sp = tg::scoreTarget(p, r, {})["song"];
        TG_CHECK(only(sp, "parse"));
    }
    return 0;
}

// Amendment 3: a MIDI file without a section map uses consecutive 8-bar blocks for the note-count guard.
std::string smfText(const Composition& c) {
    const auto b = midi::writeSmf(midi::compositionToSmf(c));
    return std::string(b.begin(), b.end());
}

int blocksCase() {
    Composition c = baseSong().song;
    c.sections.clear();
    for (auto& t : c.tracks) {  // 20 bars: bars 1-8 repeated
        const auto first = t.notes;
        for (int k = 1; k < 3; ++k)
            for (auto n : first) {
                n.start += k * 8 * kBar;
                n.id += static_cast<StableId>(k * 1000);
                if (n.start < 20 * kBar) t.notes.push_back(n);
            }
    }
    auto v1 = tg::loadMidiInput(smfText(c));
    TG_CHECK(v1);
    const auto& sec = v1.value().sections;
    TG_CHECK(sec.size() == 3 && sec[1].firstBar == 8 && sec[1].bars == 8 && sec[2].bars == 4);
    // Remove 6 keys notes from bars 9-10: over 15% of the block's 32 plus 1, under it for the lane's 80.
    Composition e = c;
    for (auto& t : e.tracks)
        if (t.name == "keys") {
            int cut = 0;
            std::vector<Note> kept;
            for (const auto& n : t.notes)
                if (cut < 6 && n.start >= 8 * kBar && n.start < 10 * kBar) ++cut;
                else kept.push_back(n);
            t.notes = kept;
        }
    auto v4 = tg::loadMidiInput(smfText(e));
    TG_CHECK(v4);
    const auto r = rules(passingTerms(v1.value()));
    TG_CHECK(gateStatus(tg::editGates(v1.value(), v4.value(), r)["gate"], "note_count") == "fail");
    return 0;
}

tg::SongInput twoLanes(std::vector<Note> keys, std::vector<Note> gtr, const ChordEvent& c) {
    tg::SongInput s = baseSong();
    lane(s, "keys").notes = std::move(keys);
    lane(s, "gtr").notes = std::move(gtr);
    s.chords.assign(8, c);
    for (int b = 0; b < 8; ++b) s.chords[static_cast<std::size_t>(b)].start = b * kBar;
    return s;
}

int count(const tg::SongInput& s, const tg::Rules& r, const std::string& family, const tg::Plan& plan = {}) {
    return tg::locateFaults(s, r, plan, nullptr).counts.at(family).value_or(-1);
}

int clashCase() {
    const auto r = rules(passingTerms(baseSong()), withFaults({"clash"}));
    // B4 against C5 over Cmaj7: a clash (pc distance 1, within 12 semitones, both at least a sixteenth).
    TG_CHECK(count(twoLanes({note(1, 0, kQ, 71)}, {note(2, 0, kQ, 72)}, chord(0, "Cmaj7", {0, 4, 7, 11})), r, "clash") == 1);
    // Db5 (b9) against C5 over C7: exempt.
    TG_CHECK(count(twoLanes({note(1, 0, kQ, 73)}, {note(2, 0, kQ, 72)}, chord(0, "C7", {0, 4, 7, 10})), r, "clash") == 0);
    // Shorter than a sixteenth, or more than 12 semitones apart: no clash.
    TG_CHECK(count(twoLanes({note(1, 0, kS / 2, 71)}, {note(2, 0, kQ, 72)}, chord(0, "C", {0, 4, 7})), r, "clash") == 0);
    TG_CHECK(count(twoLanes({note(1, 0, kQ, 59)}, {note(2, 0, kQ, 72)}, chord(0, "C", {0, 4, 7})), r, "clash") == 0);
    return 0;
}

int wrongChordCase() {
    const auto r = rules(passingTerms(baseSong()), withFaults({"wrong_chord"}));
    auto withBass = [](std::vector<Note> notes, const ChordEvent& c) {
        auto s = twoLanes({}, {}, c);
        lane(s, "bass").notes = std::move(notes);
        return s;
    };
    const auto cMaj = chord(0, "C", {0, 4, 7});
    TG_CHECK(count(withBass({note(1, 0, kQ, 42)}, cMaj), r, "wrong_chord") == 1);       // F#2 on beat 1
    TG_CHECK(count(withBass({note(1, kQ, kQ, 42)}, cMaj), r, "wrong_chord") == 0);      // beat 2 is not checked
    TG_CHECK(count(withBass({note(1, 0, kS, 42)}, cMaj), r, "wrong_chord") == 0);       // shorter than a quarter
    TG_CHECK(count(withBass({note(1, 2 * kQ, kQ, 37), note(2, 3 * kQ, kQ, 36)}, cMaj), r, "wrong_chord") == 0);  // approach
    const auto b3 = withBass({note(1, 0, kQ, 39)}, cMaj);  // Eb over C major
    TG_CHECK(count(b3, r, "wrong_chord") == 1);
    tg::Plan plan;
    plan.modalSections.push_back(Json(1));
    TG_CHECK(count(b3, r, "wrong_chord", plan) == 0);  // b3 in a declared blues or dorian section
    return 0;
}

int clutterCase() {
    Json extra = withFaults({"clutter"});
    extra["lanes"].push(Json(JsonObject{{"name", Json("bass")}, {"class", Json("comping")}}));
    extra["lanes"].mutArray().erase(extra["lanes"].mutArray().begin() + 2);  // bass: comping instead of bass
    const auto r = rules(passingTerms(baseSong()), extra);
    auto sixteenths = [](int n, int offset, int step, int pitch) {
        std::vector<Note> v;
        for (int i = 0; i < n; ++i) v.push_back(note(static_cast<StableId>(pitch * 1000 + i), (offset + i * step) * kS, kS, pitch));
        return v;
    };
    auto song = [&](std::vector<Note> a, std::vector<Note> b, std::vector<Note> c) {
        auto s = twoLanes(std::move(a), std::move(b), chord(0, "C", {0, 4, 7}));
        lane(s, "bass").notes = std::move(c);
        return s;
    };
    TG_CHECK(count(song(sixteenths(8, 0, 1, 64), sixteenths(8, 0, 1, 67), sixteenths(8, 0, 1, 48)), r, "clutter") == 1);  // 3 lanes, 2 beats
    TG_CHECK(count(song(sixteenths(4, 0, 1, 64), sixteenths(4, 0, 1, 67), sixteenths(4, 0, 1, 48)), r, "clutter") == 0);  // 1 beat only
    TG_CHECK(count(song(sixteenths(8, 0, 1, 64), sixteenths(8, 0, 1, 67), {}), r, "clutter") == 0);                     // 2 lanes
    TG_CHECK(count(song(sixteenths(4, 0, 3, 64), sixteenths(4, 1, 3, 67), sixteenths(4, 2, 3, 48)), r, "clutter") == 0);  // hocket
    return 0;
}

int stabCase() {
    const auto r = rules(passingTerms(baseSong()), withFaults({"stab"}));
    auto s = twoLanes({note(1, 0, 3 * kS, 72), note(2, kQ, kS, 72)}, {}, chord(0, "C", {0, 4, 7}));
    tg::Plan plan;
    TG_CHECK(count(s, r, "stab", plan) == 0);  // keys is not a declared stab lane
    plan.stabLanes.insert("keys");
    TG_CHECK(count(s, r, "stab", plan) == 1);  // the 3-sixteenth note is a line note in a stab lane
    TG_CHECK(tg::locateFaults(s, rules(passingTerms(baseSong())), plan, nullptr).counts.at("stab") == std::nullopt);  // not configured
    return 0;
}

// MG-3716: the two v4 pilot false positives, on chart fixtures whose builder humanizes from one seeded stream
// (tests/fixtures/target/gate-matching), and the 15 percent band and the parent's section map on planted songs.
tg::SongInput chartAt(const std::string& dir, const std::string& name) {
    std::ifstream f(dir + "/" + name + ".mgchart", std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    auto in = tg::loadChartInput(bytes, chart::Dialect::Funk);
    if (!in) std::printf("chart %s refused: %s\n", name.c_str(), in.error().message.c_str());
    return in.value();
}

int gateMatchingCase(const std::string& dir) {
    Json gate = Json::object();
    gate["register_semitones"] = 5;
    gate["note_count_share"] = 0.15;
    gate["note_count_slack"] = 0;  // the locked rules files' value: no allowance beyond the 15 percent
    gate["onset_tolerance_quarters"] = 0.125;
    Json extra = Json::object();
    extra["gate"] = gate;
    const auto v1 = chartAt(dir, "v1");
    const auto r = rules(passingTerms(v1), extra);
    auto status = [&](const tg::SongInput& parent, const tg::SongInput& child, const std::string& reason) {
        return gateStatus(tg::editGates(parent, child, r)["gate"], reason);
    };
    TG_CHECK(r.gate.noteCountSlack == 0);
    TG_CHECK(status(v1, v1, "onset_shift") == "pass" && status(v1, v1, "note_count") == "pass");
    // AC-1 (pilot 114 c02, 169 c04): the talk call's Bb4 Ab4 becomes Ab4 Gb4 at the same onsets. The parent's Ab4 sits
    // one step after the child's; matched by lane and onset, nothing moved.
    const auto repitch = chartAt(dir, "repitch");
    TG_CHECK(status(v1, repitch, "onset_shift") == "pass");
    TG_CHECK(status(v1, repitch, "note_count") == "pass");
    // AC-2 (pilot 084 c02, 166 c02/c03): one added bass note per bar of section A (28 -> 32, 14 percent). The builder's
    // random stream moves every later attack by a few ticks, and section B's crash sounds 2 ticks before its bar line
    // in the child but 1 tick after it in the parent; it still counts in section B, and nothing reads as moved.
    const auto add = chartAt(dir, "add");
    TG_CHECK(status(v1, add, "note_count") == "pass");
    TG_CHECK(status(v1, add, "onset_shift") == "pass");
    // Beyond the band: two of seven bass notes per bar removed in section A (28 -> 20, 29 percent) fails, on that
    // lane-section only, and the removed notes are not shifts.
    const auto thin = chartAt(dir, "thin");
    TG_CHECK(status(v1, thin, "note_count") == "fail");
    const Json thinGates = tg::editGates(v1, thin, r);
    const Json off = [&] {
        for (const auto& g : thinGates["gate"].asArray())
            if (g["reason"].asString() == "note_count") return g["detail"];
        return Json();
    }();
    TG_CHECK(off.size() == 1 && off.asArray()[0]["section"].asInt() == 1 && off.asArray()[0]["v1"].asInt() == 28 &&
             off.asArray()[0]["v4"].asInt() == 20);
    TG_CHECK(status(v1, thin, "onset_shift") == "pass");

    // Planted: the band edges per lane-section (keys: 16 notes in each 4-bar section; 15 percent = 2.4 notes).
    auto p1 = baseSong();
    p1.sections = {{"A", 0, 4}, {"B", 4, 4}};
    p1.song.sections.clear();
    const auto rp = rules(passingTerms(p1), extra);
    auto planted = [&](const tg::SongInput& child, const std::string& reason) {
        return gateStatus(tg::editGates(p1, child, rp)["gate"], reason);
    };
    auto drop = [&](int n) {  // drop n keys notes from section B
        auto c = p1;
        auto& k = lane(c, "keys").notes;
        for (int i = 0; i < n; ++i)
            for (auto it = k.begin(); it != k.end(); ++it)
                if (it->start >= 4 * kBar) {
                    k.erase(it);
                    break;
                }
        return c;
    };
    TG_CHECK(planted(drop(2), "note_count") == "pass");  // 2 of 16: within 2.4
    TG_CHECK(planted(drop(3), "note_count") == "fail");  // 3 of 16: beyond
    auto added = p1;
    lane(added, "keys").notes.push_back(note(9100, 4 * kBar + kS, kS, 69));
    lane(added, "keys").notes.push_back(note(9101, 5 * kBar + kS, kS, 69));
    TG_CHECK(planted(added, "note_count") == "pass");  // 18 of 16: within 2.4
    // An attack nudged a few ticks before a section start counts in that section; one a sixteenth before does not
    // (with a zero band, so that one note across a section line fails).
    Json zeroGate = gate;
    zeroGate["note_count_share"] = 0.0;
    zeroGate["note_count_floor"] = 0;  // MG-3716 amendment 001: the literal band, without the one-note floor
    Json zeroExtra = Json::object();
    zeroExtra["gate"] = zeroGate;
    const auto rz = rules(passingTerms(p1), zeroExtra);
    auto zero = [&](const tg::SongInput& child) { return gateStatus(tg::editGates(p1, child, rz)["gate"], "note_count"); };
    auto nudged = p1;
    for (auto& n : lane(nudged, "bass").notes)
        if (n.start == 4 * kBar) n.start -= 3;
    TG_CHECK(zero(nudged) == "pass" && planted(nudged, "onset_shift") == "pass");
    auto early = p1;
    for (auto& n : lane(early, "bass").notes)
        if (n.start == 4 * kBar) n.start -= kS;
    TG_CHECK(zero(early) == "fail");
    // MG-3716 amendment 001: max(15 percent, 1 note) per lane-section. With a zero share, one added note passes under the
    // default floor of 1 and fails at floor 0 (the literal band); two added notes fail under the floor.
    TG_CHECK(rp.gate.noteCountFloor == 1);
    Json floorGate = gate;
    floorGate["note_count_share"] = 0.0;
    Json floorExtra = Json::object();
    floorExtra["gate"] = floorGate;
    const auto rf = rules(passingTerms(p1), floorExtra);
    TG_CHECK(rf.gate.noteCountFloor == 1);
    auto floorStatus = [&](const tg::SongInput& child) { return gateStatus(tg::editGates(p1, child, rf)["gate"], "note_count"); };
    auto one = p1;
    lane(one, "keys").notes.push_back(note(9200, 4 * kBar + kS, kS, 69));
    auto two = one;
    lane(two, "keys").notes.push_back(note(9201, 5 * kBar + kS, kS, 69));
    TG_CHECK(floorStatus(one) == "pass");
    TG_CHECK(floorStatus(two) == "fail");
    TG_CHECK(zero(one) == "fail");
    // Amendment 001 clarification: a fractional or negative floor is refused.
    for (double bad : {1.5, -1.0}) {
        Json badGate = gate;
        badGate["note_count_floor"] = bad;
        Json badExtra = Json::object();
        badExtra["gate"] = badGate;
        TG_CHECK(!tg::parseRules(rulesText(passingTerms(p1), badExtra)));
    }
    // AC-3: the child's own section map is ignored; the parent's decides.
    auto remapped = p1;
    remapped.sections = {{"X", 0, 2}, {"Y", 2, 6}};
    TG_CHECK(planted(remapped, "note_count") == "pass");
    auto reparent = p1;
    reparent.sections = {{"X", 0, 2}, {"Y", 2, 6}};
    TG_CHECK(gateStatus(tg::editGates(reparent, drop(3), rp)["gate"], "note_count") == "pass");  // 3 of 24 in Y: within 3.6
    // AC-1 planted: a re-pitched bass note with its own pitch one beat away in the parent is not a shift, and a
    // real move still is.
    auto rp1 = p1;
    lane(rp1, "bass").notes[1].pitch = lane(rp1, "bass").notes[0].pitch;
    TG_CHECK(planted(rp1, "onset_shift") == "pass");
    auto moved = p1;
    lane(moved, "bass").notes[2].start += kQ / 2;
    TG_CHECK(planted(moved, "onset_shift") == "fail");
    return 0;
}

// MG-3718 (research 16a): the hook gate never passes unmeasured. Without a lock-check record it matches v1's hook notes
// against v4 by lane, onset and duration; with no hook definition at all it fails hook_not_measured (MG-3725).
int hookCase() {
    const auto v1 = baseSong();
    const auto r = rules(passingTerms(v1));
    auto hookRow = [&](const tg::SongInput& v4, const tg::CheckInputs& in) {
        const Json report = tg::checkTarget(v1, v4, r, in);
        for (const auto& g : report["v4"]["gate"].asArray())
            if (g["reason"].asString() == "hook") return g;
        return Json();
    };
    const auto in = hooked(v1);
    TG_CHECK(hookRow(v1, in)["status"].asString() == "pass");
    TG_CHECK(hookRow(v1, in)["detail"]["source"].asString() == "plan");
    // A few ticks of humanizer jitter on the hook note: intact.
    auto jitter = v1;
    lane(jitter, "gtr").notes[0].start += 3;
    TG_CHECK(hookRow(jitter, in)["status"].asString() == "pass");
    // A re-pitched hook note: broken (changed), no trace needed.
    auto repitched = v1;
    lane(repitched, "gtr").notes[0].pitch += 2;
    const Json broken = hookRow(repitched, in);
    TG_CHECK(broken["status"].asString() == "fail" && broken["detail"]["changed"].asArray()[0]["kind"].asString() == "changed");
    TG_CHECK(hasReason(tg::checkTarget(v1, repitched, r, in)["v4"], "hook"));
    // A removed or moved hook note: broken (missing).
    auto moved = v1;
    lane(moved, "gtr").notes[0].start += kQ;
    TG_CHECK(hookRow(moved, in)["detail"]["changed"].asArray()[0]["kind"].asString() == "missing");
    // No hook definition and no record: the check refuses with hook_not_measured (MG-3725); editGates (section 9
    // harness) keeps the hook unmeasured instead.
    const Json none = hookRow(v1, {});
    TG_CHECK(none["status"].asString() == "fail" && none["detail"].asString() == "hook_not_measured");
    TG_CHECK(hasReason(tg::checkTarget(v1, v1, r, {})["v4"], "hook_not_measured") && !hasReason(tg::checkTarget(v1, v1, r, {})["v4"], "hook"));
    TG_CHECK(tg::checkTarget(v1, v1, r, {})["v4"]["chart"].asDouble() == 0.0);
    TG_CHECK(gateStatus(tg::editGates(v1, v1, r)["gate"], "hook") == "not_measured");
    TG_CHECK(gateStatus(tg::editGates(v1, repitched, r, in)["gate"], "hook") == "fail");
    // The plan's hook key parses; a malformed one is refused.
    auto plan = tg::parsePlan(R"({"schema":"mg.target.plan/1","hook":{"lead":"gtr","ids":["L1","L2"]}})");
    TG_CHECK(plan && plan.value().hookLead == "gtr" && plan.value().hookIds.size() == 2);
    TG_CHECK(!tg::parsePlan(R"({"schema":"mg.target.plan/1","hook":{"lead":"gtr","ids":[]}})"));
    // Hook ids need a chart v1.
    TG_CHECK(!tg::hookFromIds(v1, "gtr", {"L1"}));
    return 0;
}

}  // namespace

// MG-3721 (research §18.3): the range row of a v4 check is parent-relative; v1's row and target score stay absolute.
int rangeParentCase() {
    auto v1 = baseSong();
    lane(v1, "bass").notes[0].pitch = 20;  // below every bass bound: an out-of-range parent
    const auto r = rules(passingTerms(v1), withFaults({"range", "parse", "clash"}));
    auto rangeRow = [&](const tg::SongInput& v4) {
        const Json rep = tg::checkTarget(v1, v4, r, hooked(v1));  // kept alive: the loop must not read a destroyed temporary
        for (const auto& g : rep["v4"]["gate"].asArray())
            if (g["reason"].asString() == "range") return g;
        return Json();
    };
    const auto lanes1 = tg::rangeByLane(v1, r);
    TG_CHECK(lanes1 && lanes1->at("bass").notes == 1 && lanes1->at("bass").margin > 0 && lanes1->at("keys").notes == 0);
    // AC-1: an edit of another lane adds nothing out of range: pass; the v1 row still fails with the absolute count.
    auto keysEdit = v1;
    lane(keysEdit, "keys").notes[0].pitch = 65;
    const Json report = tg::checkTarget(v1, keysEdit, r, hooked(v1));
    TG_CHECK(rangeRow(keysEdit)["status"].asString() == "pass");
    TG_CHECK(rangeRow(keysEdit)["code"].asString() == "chart.gate.range");
    TG_CHECK(gateStatus(report["v1"]["gate"], "range") == "fail" && hasReason(report["v1"], "range"));
    TG_CHECK(report["v4"]["faults"]["counts"]["range"].asInt() == 1);  // the located faults list is unchanged
    TG_CHECK(gateStatus(tg::editGates(v1, keysEdit, r)["gate"], "range") == "pass");
    TG_CHECK(gateStatus(tg::checkTarget(v1, v1, r, hooked(v1))["v4"]["gate"], "range") == "pass");
    // AC-2: one added out-of-range note in a lane fails and names the lane.
    auto added = v1;
    lane(added, "bass").notes[1].pitch = 20;
    const Json a = rangeRow(added);
    TG_CHECK(a["status"].asString() == "fail" && a["detail"].size() == 1);
    TG_CHECK(a["detail"].asArray()[0]["lane"].asString() == "bass" && a["detail"].asArray()[0]["kind"].asString() == "added");
    TG_CHECK(a["detail"].asArray()[0]["v1_notes"].asInt() == 1 && a["detail"].asArray()[0]["v4_notes"].asInt() == 2);
    TG_CHECK(gateStatus(tg::editGates(v1, added, r)["gate"], "range") == "fail");
    // AC-3: the parent's note pushed further out widens the margin and fails.
    auto widened = v1;
    lane(widened, "bass").notes[0].pitch = 17;
    const Json w = rangeRow(widened);
    TG_CHECK(w["status"].asString() == "fail" && w["detail"].asArray()[0]["kind"].asString() == "widened");
    TG_CHECK(w["detail"].asArray()[0]["v4_margin"].asInt() == w["detail"].asArray()[0]["v1_margin"].asInt() + 3);
    // A fault removed by the edit passes; a fault moved inward plus a new one in the same lane fails on the count.
    auto fixed = v1;
    lane(fixed, "bass").notes[0].pitch = 36;
    TG_CHECK(rangeRow(fixed)["status"].asString() == "pass");
    auto swap = v1;
    lane(swap, "bass").notes[0].pitch = 36;
    lane(swap, "bass").notes[1].pitch = 20;
    TG_CHECK(rangeRow(swap)["status"].asString() == "pass");  // same count, same margin: a moved fault of equal size
    auto swapMore = swap;
    lane(swapMore, "bass").notes[2].pitch = 21;
    TG_CHECK(rangeRow(swapMore)["status"].asString() == "fail");
    // US2: target score of the parent keeps the absolute row (gate 0) and the scores do not depend on the check.
    const Json sc = tg::scoreTarget(v1, r, {})["song"];
    TG_CHECK(gateStatus(sc["gate"], "range") == "fail" && sc["chart"].asDouble() == 0.0);
    TG_CHECK(near(report["v4"]["graded"].asDouble(), tg::scoreTarget(keysEdit, r, {})["song"]["graded"].asDouble()));
    // Range not configured: not_measured, as before.
    const auto noRange = rules(passingTerms(v1), withFaults({"parse"}));
    TG_CHECK(!tg::rangeByLane(v1, noRange));
    TG_CHECK(gateStatus(tg::checkTarget(v1, added, noRange, hooked(v1))["v4"]["gate"], "range") == "not_configured");  // MG-3725
    return 0;
}

// MG-3722 (decision 302, research §18.4 and P3): range bounds by General MIDI program, never by the role word.
int rangeBoundsCase() {
    const auto base = baseSong();
    auto ruleSet = [&](const Json& lanes) {
        Json extra = withFaults({"range"});
        if (lanes.isArray()) extra["lanes"] = lanes;
        return rules(passingTerms(base), extra);
    };
    const auto r = ruleSet(Json());
    // One planted lane of the given program and role word, playing the given pitches.
    auto planted = [&](const std::string& name, TrackRole role, int program, std::vector<int> pitches) {
        tg::SongInput s = base;
        Track t = track(50, name, role, 3, program);
        StableId id = 5000;
        Tick at = 0;
        for (int p : pitches) t.notes.push_back(note(++id, at, kQ, p)), at += kBar;
        s.song.tracks = {t};
        return s;
    };
    auto outCount = [&](const tg::SongInput& s, const tg::Rules& rr) { return *tg::locateFaults(s, rr, {}, nullptr).counts.at("range"); };
    auto inRange = [&](const std::string& name, TrackRole role, int program, int pitch) {
        return outCount(planted(name, role, program, {pitch}), r) == 0;
    };
    // US1: bass 23..67 (program 33), guitar 35..88 (program 29), industrial lead guitar to 91, synths open, piano unchanged.
    TG_CHECK(inRange("bass", TrackRole::Bass, 33, 23) && inRange("bass", TrackRole::Bass, 33, 67));
    TG_CHECK(!inRange("bass", TrackRole::Bass, 33, 22) && !inRange("bass", TrackRole::Bass, 33, 68));
    TG_CHECK(inRange("gtr", TrackRole::Guitar, 29, 35) && inRange("gtr", TrackRole::Guitar, 29, 88));
    TG_CHECK(!inRange("gtr", TrackRole::Guitar, 29, 34) && !inRange("gtr", TrackRole::Guitar, 29, 89));
    TG_CHECK(inRange("15 Guitar lead and squeals", TrackRole::Guitar, 30, 91));
    TG_CHECK(!inRange("15 Guitar lead and squeals", TrackRole::Guitar, 30, 92));
    TG_CHECK(!inRange("gtr", TrackRole::Guitar, 30, 91));  // a non-lead guitar keeps 88
    auto industrial = planted("lead guitar", TrackRole::Guitar, 30, {91});
    industrial.song.metadata["mgchart.dialect"] = "industrial";
    TG_CHECK(outCount(industrial, r) == 0);
    for (int program : {38, 39, 89, 81, 50, 62})
        TG_CHECK(inRange("synth", TrackRole::Pad, program, 0) && inRange("synth", TrackRole::Pad, program, 127));
    // MG-2007: a trumpet (program 56) in the lead role has the brass bounds 54..82; the same note on a synth lead stays allowed.
    TG_CHECK(inRange("lead", TrackRole::Lead, 56, 54) && inRange("lead", TrackRole::Lead, 56, 82));
    TG_CHECK(!inRange("lead", TrackRole::Lead, 56, 53) && !inRange("lead", TrackRole::Lead, 56, 83));
    TG_CHECK(outCount(planted("lead", TrackRole::Lead, 56, {90}), r) == 1);
    TG_CHECK(inRange("lead", TrackRole::Lead, 81, 90));
    TG_CHECK(inRange("piano", TrackRole::Piano, 0, 21) && inRange("piano", TrackRole::Piano, 0, 108) && !inRange("piano", TrackRole::Piano, 0, 20));
    TG_CHECK(tg::rangeFamilyFor(4, false).low == 28 && tg::rangeFamilyFor(4, false).high == 103);  // electric piano unchanged
    // US2: the program decides. A rules lane with role winds and a bass program gets bass bounds (AC-4).
    Json lanes = Json::array();
    lanes.push(Json(JsonObject{{"name", Json("winds")}, {"class", Json("horn")}, {"role", Json("winds")}}));
    const auto rw = ruleSet(lanes);
    TG_CHECK(outCount(planted("winds", TrackRole::Winds, 33, {30}), rw) == 0);
    TG_CHECK(inRange("tenor", TrackRole::Winds, 66, 45));   // tenor sax, not the flute's 60
    TG_CHECK(!inRange("tenor", TrackRole::Winds, 66, 43));
    TG_CHECK(tg::rangeFamilyFor(66, false).family == "winds" && tg::rangeFamilyFor(57, false).family == "brass");
    // FR-004: a margin above 12 carries the role diagnostic; 12 does not.
    auto detail = [&](const tg::SongInput& s, const tg::Rules& rr) {
        for (const auto& f : tg::locateFaults(s, rr, {}, nullptr).list)
            if (f.family == "range") return f.detail;
        return std::string();
    };
    const std::string far = detail(planted("winds", TrackRole::Winds, 33, {10}), rw);  // 13 below 23
    TG_CHECK(far.find("role check: program 33 is bass, lane role winds (disagrees)") != std::string::npos);
    TG_CHECK(detail(planted("bass", TrackRole::Bass, 33, {11}), r).find("role check") == std::string::npos);  // 12 below
    TG_CHECK(detail(planted("bass", TrackRole::Bass, 33, {10}), r).find("(agrees)") != std::string::npos);
    // The lane report of the census.
    const auto rep = tg::laneReports(planted("winds", TrackRole::Winds, 33, {10, 40}), rw);
    TG_CHECK(rep.size() == 1 && rep[0].program == 33 && rep[0].role == roleName(TrackRole::Winds) && rep[0].range.family == "bass");
    TG_CHECK(rep[0].notes == 2 && rep[0].outOfRange == 1 && rep[0].margin == 13 && !rep[0].roleAgrees && rep[0].diagnostic);
    TG_CHECK(tg::laneReports(base, r).size() == 3);  // drums are never range-checked
    return 0;
}

// MG-3724 round 2 (owner decision 309, research chart2 §22): in a check the edit's graded part averages over the
// parent's scored families (R1) and credits hook_development and energy_arc at min(edit, parent) (R2).
namespace {
const Json* creditedRow(const Json& v4, const std::string& family) {
    for (const auto& f : v4["credited"]["families"].asArray())
        if (f["family"].asString() == family) return &f;
    return nullptr;
}
bool listed(const Json& a, const std::string& s) {
    for (const auto& x : a.asArray())
        if (x.asString() == s) return true;
    return false;
}
}  // namespace

int creditedCase() {
    const auto v1 = baseSong();
    // An edit that empties material: the guitar and the drums lose every note.
    auto emptied = v1;
    lane(emptied, "gtr").notes.clear();
    lane(emptied, "drums").notes.clear();
    const auto a = tg::metricValues(v1.song), b = tg::metricValues(emptied.song);
    std::string gone, stable;
    double goneV = 0, stableV = 0;
    for (const auto& [id, m] : a) {
        const auto it = b.find(id);
        if (m.unknown || !std::isfinite(m.value)) continue;
        if (gone.empty() && (it == b.end() || it->second.unknown)) gone = id, goneV = m.value;
        if (stable.empty() && it != b.end() && !it->second.unknown && it->second.value == m.value) stable = id, stableV = m.value;
    }
    TG_CHECK(!gone.empty() && !stable.empty());
    // Parent: groove_lock 0.6 (the metric the edit loses), form_contrast 1. GRADED 0.8.
    const auto r = rules(arr({lowerAt(gone, "groove_lock", goneV, 0.6), lowerAt(stable, "form_contrast", stableV - 100, 1)}));
    // AC-3a: the emptied family counts 0, so the CHART does not rise (own single-song value would be 1.0).
    const Json e = tg::checkTarget(v1, emptied, r, hooked(v1));
    TG_CHECK(near(e["v1"]["graded"].asDouble(), 0.8));
    TG_CHECK(near(e["v4"]["graded_own"].asDouble(), 1.0));
    TG_CHECK(near(e["v4"]["graded"].asDouble(), 0.5));
    TG_CHECK(e["v4"]["graded"].asDouble() <= e["v1"]["graded"].asDouble());
    TG_CHECK(creditedRow(e["v4"], "groove_lock") && (*creditedRow(e["v4"], "groove_lock"))["own"].isNull());
    TG_CHECK(e["v4"]["credited"]["rule"].asString() == "parent_families_capped/1");
    TG_CHECK(near(e["v4"]["chart"].asDouble(), e["v4"]["gate_value"].asInt() == 1 ? 0.5 : 0.0));
    TG_CHECK(near(tg::scoreTarget(emptied, r, {})["song"]["graded"].asDouble(), 1.0));  // target score unchanged
    // AC-3c: the reverse edit makes groove_lock measurable; it is left out (parent has only form_contrast).
    const Json n = tg::checkTarget(emptied, v1, r, hooked(emptied));
    TG_CHECK(listed(n["v4"]["credited"]["left_out"], "groove_lock") && !creditedRow(n["v4"], "groove_lock"));
    TG_CHECK(near(n["v4"]["graded_own"].asDouble(), 0.8) && near(n["v4"]["graded"].asDouble(), 1.0));
    // AC-3b: a metric whose value rises in an edit (one more keys note per bar) raises energy_arc or hook_development;
    // the credited value equals the parent's. The reverse edit lowers it and is credited at the edit's own value.
    auto busier = v1;
    for (int bar = 0; bar < 8; ++bar) lane(busier, "keys").notes.push_back(note(static_cast<StableId>(9000 + bar), bar * kBar + kQ, kQ, 72));
    const auto c = tg::metricValues(busier.song);
    std::string up;
    double upV = 0;
    for (const auto& [id, m] : a) {
        const auto it = c.find(id);
        if (!m.unknown && std::isfinite(m.value) && it != c.end() && !it->second.unknown && std::isfinite(it->second.value) &&
            it->second.value > m.value + 0.05 && it->second.value < m.value + 0.3) {
            up = id, upV = m.value;
            break;
        }
    }
    TG_CHECK(!up.empty());
    for (const std::string fam : {"energy_arc", "hook_development"}) {
        const auto rc = rules(arr({lowerAt(up, fam, upV, 0.6), lowerAt(stable, "form_contrast", stableV - 100, 1)}));
        const Json raised = tg::checkTarget(v1, busier, rc, hooked(v1));
        const Json* row = creditedRow(raised["v4"], fam);
        TG_CHECK(row && (*row)["capped"].asBool() && (*row)["own"].asDouble() > 0.6 + 1e-9);
        TG_CHECK(near((*row)["credited"].asDouble(), 0.6) && near((*row)["parent"].asDouble(), 0.6));
        TG_CHECK(near(raised["v4"]["graded"].asDouble(), 0.8));
        // Not capped: the same rise in groove_lock is credited.
        const auto rg = rules(arr({lowerAt(up, "groove_lock", upV, 0.6), lowerAt(stable, "form_contrast", stableV - 100, 1)}));
        TG_CHECK(tg::checkTarget(v1, busier, rg, hooked(v1))["v4"]["graded"].asDouble() > 0.8 + 1e-9);
        // A fall in a capped family is credited at the edit's lower value.
        const auto rl = rules(arr({lowerAt(up, fam, c.at(up).value, 0.6), lowerAt(stable, "form_contrast", stableV - 100, 1)}));
        const Json fell = tg::checkTarget(busier, v1, rl, hooked(busier));
        const Json* frow = creditedRow(fell["v4"], fam);
        TG_CHECK(frow && (*frow)["own"].asDouble() < 0.6 && near((*frow)["credited"].asDouble(), (*frow)["own"].asDouble()));
    }
    // No-op identity: a check of the parent against itself credits exactly the parent's GRADED and CHART.
    const Json same = tg::checkTarget(v1, v1, r, hooked(v1));
    TG_CHECK(same["v4"]["graded"].asDouble() == same["v1"]["graded"].asDouble());
    TG_CHECK(same["v4"]["chart"].asDouble() == same["v1"]["chart"].asDouble());
    // Bit identity for sums whose value depends on the order (for example 0.55 + 0.55 + 0.6): the credited mean adds the
    // families in the order the single-song GRADED does.
    const auto k = known(v1);
    TG_CHECK(k.size() >= 3);
    for (double x : {0.55, 0.6, 0.85})
        for (double y : {0.55, 0.6, 0.85})
            for (double z : {0.55, 0.6, 0.85}) {
                const auto r3 = rules(arr({lowerAt(k[0].first, "voice_leading_harmony", k[0].second, x),
                                           lowerAt(k[1].first, "groove_lock", k[1].second, y),
                                           lowerAt(k[2].first, "arrangement_texture", k[2].second, z)}));
                const Json three = tg::checkTarget(v1, v1, r3, hooked(v1));
                TG_CHECK(three["v4"]["graded"].asDouble() == three["v1"]["graded"].asDouble());
            }
    return 0;
}

// MG-3725 (research P1, §16a): on the v4 side of a check every configured gate that cannot measure refuses with
// <gate>_not_measured; a gate the rules leave out says not_configured; v1, target score and editGates are unchanged.
// The first element of a JSON array, or null when the array is empty or missing (never indexes past the end).
Json first(const Json& a) { return a.size() > 0 ? a.asArray()[0] : Json(); }

int notMeasuredCase() {
    const auto v1 = baseSong();
    const auto k = known(v1);
    auto reasons = [](const Json& song) {
        std::vector<std::string> v;
        for (const auto& x : song["reasons"].asArray()) v.push_back(x.asString());
        return v;
    };
    auto row = [](const Json& song, const std::string& reason) {
        for (const auto& g : song["gate"].asArray())
            if (g["reason"].asString() == reason) return g;
        return Json();
    };
    // Every gate configured and measured: no refusal.
    Json terms = passingTerms(v1);
    terms.push(term(k[1].first, "groove_lock", "lower", k[1].second - 2, 0, 0, k[1].second + 2, "gate"));  // k[0] is passingTerms' graded term
    const auto full = rules(terms, withFaults({"range", "parse", "clash", "wrong_chord", "clutter", "stab"}));
    const Json ok = tg::checkTarget(v1, v1, full, hooked(v1));
    TG_CHECK(ok["verdict"].asString() == "PASS" && ok["v4"]["reasons"].size() == 0);
    for (const auto& g : ok["v4"]["gate"].asArray())
        TG_CHECK(g["status"].asString() != "not_measured" && g["status"].asString() != "not_configured");
    // AC-1: no hook definition.
    const Json noHook = tg::checkTarget(v1, v1, full, {})["v4"];
    TG_CHECK(reasons(noHook) == std::vector<std::string>{"hook_not_measured"});
    TG_CHECK(row(noHook, "hook")["status"].asString() == "fail" && row(noHook, "hook")["detail"].asString() == "hook_not_measured");
    TG_CHECK(row(noHook, "hook")["code"].asString() == "chart.gate.hook" && noHook["chart"].asDouble() == 0.0);
    // AC-2 / research §25: gate terms by what the parent and the edit can measure.
    std::string unknownMetric;
    for (const auto& [id, m] : tg::metricValues(v1.song))
        if (m.unknown && id.find("velocity") == std::string::npos && id.find("loudness") == std::string::npos) {
            unknownMetric = id;
            break;
        }
    TG_CHECK(!unknownMetric.empty());
    const auto faults6 = withFaults({"range", "parse", "clash", "wrong_chord", "clutter", "stab"});
    // (a) unknown in the parent and the edit (funk 114/139, development.transformation_diversity): not applied, no
    // refusal, named under not_measured on both sides; the no-op CHART is bit-equal to the single-song CHART.
    Json unknownTerms = terms;
    unknownTerms.push(term(unknownMetric, "form_contrast", "lower", 0, 0, 0, 1, "gate"));
    const auto unknownRules = rules(unknownTerms, faults6);
    const Json both = tg::checkTarget(v1, v1, unknownRules, hooked(v1));
    const Json gt = both["v4"];
    TG_CHECK(reasons(gt).empty() && both["verdict"].asString() == "PASS");
    TG_CHECK(row(gt, "gate_term")["status"].asString() == row(both["v1"], "gate_term")["status"].asString());
    for (const Json& side : {both["v1"], gt}) {
        const Json named = row(side, "gate_term")["not_measured"];
        TG_CHECK(named.size() == 1 && named.asArray()[0]["metric"].asString() == unknownMetric);
    }
    TG_CHECK(gt["chart"].asDouble() == both["v1"]["chart"].asDouble() && gt["graded"].asDouble() == gt["graded_own"].asDouble());
    TG_CHECK(!row(tg::scoreTarget(v1, unknownRules, {})["song"], "gate_term").contains("not_measured"));  // score unchanged
    // Research ruling: every gate term unknown in the parent shows gate_terms_all_unmeasured on both sides.
    Json onlyUnknown = passingTerms(v1);
    onlyUnknown.push(term(unknownMetric, "form_contrast", "lower", 0, 0, 0, 1, "gate"));
    const Json all = tg::checkTarget(v1, v1, rules(onlyUnknown, faults6), hooked(v1));
    for (const char* side : {"v1", "v4"}) {
        const Json g = row(all[side], "gate_term");
        TG_CHECK(g["gate_terms_all_unmeasured"].asBool() && g["status"].asString() == "pass");
    }
    TG_CHECK(reasons(all["v4"]).empty());
    TG_CHECK(!row(gt, "gate_term").contains("gate_terms_all_unmeasured"));  // one gate term measured: no flag
    // A metric known in the parent and unknown in an edit that empties the guitar and the drums.
    auto emptied = v1;
    lane(emptied, "gtr").notes.clear();
    lane(emptied, "drums").notes.clear();
    const auto av = tg::metricValues(v1.song), ev = tg::metricValues(emptied.song);
    std::string gone;
    double goneV = 0;
    const Json graded = passingTerms(v1);  // named: a range-for over a temporary's asArray() would dangle (GCC)
    auto inTerms = [&](const std::string& id) {
        for (const auto& t : graded.asArray())
            if (t["metric"].asString() == id) return true;
        return false;
    };
    for (const auto& [id, m] : av) {
        const auto it = ev.find(id);
        if (!m.unknown && std::isfinite(m.value) && (it == ev.end() || it->second.unknown) && !inTerms(id)) {
            gone = id, goneV = m.value;
            break;
        }
    }
    TG_CHECK(!gone.empty());
    auto withGate = [&](double p5, double p95) {
        Json t = passingTerms(v1);  // the only gate term is the one under test
        t.push(term(gone, "form_contrast", "lower", p5, 0, 0, p95, "gate"));
        return rules(t, faults6);
    };
    auto has = [&](const Json& song, const std::string& reason) {
        const auto v = reasons(song);
        return std::find(v.begin(), v.end(), reason) != v.end();
    };
    // (b) known in the parent, unknown in the edit: refuses as gate_term_not_measured, naming the term.
    const Json lostJ = tg::checkTarget(v1, emptied, withGate(goneV - 1, goneV + 1), hooked(v1))["v4"];
    TG_CHECK(has(lostJ, "gate_term_not_measured") && lostJ["chart"].asDouble() == 0.0);
    TG_CHECK(row(lostJ, "gate_term")["status"].asString() == "fail" && row(lostJ, "gate_term")["detail"].asString() == "gate_term_not_measured");
    TG_CHECK(first(row(lostJ, "gate_term")["not_measured"])["metric"].asString() == gone);
    // The edit gates (factory and morph previews) never pass case b: the row fails the same way and zeroes the edit.
    const Json eg = tg::editGates(v1, emptied, withGate(goneV - 1, goneV + 1));
    TG_CHECK(gateStatus(eg["gate"], "gate_term") == "fail" && eg["zero"].asBool());
    bool egReason = false;
    for (const auto& x : eg["reasons"].asArray()) egReason = egReason || x.asString() == "gate_term_not_measured";
    TG_CHECK(egReason);
    // (c) unknown in the parent, known in the edit: applied. Out of the band fails as gate_term; inside passes.
    const Json outJ = tg::checkTarget(emptied, v1, withGate(goneV + 1, goneV + 3), hooked(emptied))["v4"];
    TG_CHECK(has(outJ, "gate_term") && row(outJ, "gate_term")["status"].asString() == "fail");
    TG_CHECK(first(row(outJ, "gate_term")["detail"])["metric"].asString() == gone);
    const Json inJ = tg::checkTarget(emptied, v1, withGate(goneV - 1, goneV + 1), hooked(emptied))["v4"];
    TG_CHECK(!has(inJ, "gate_term") && !has(inJ, "gate_term_not_measured") && row(inJ, "gate_term")["status"].asString() == "pass");
    // Both missing: each listed, in the fixed gate order (hook before gate_term).
    TG_CHECK((reasons(tg::checkTarget(v1, v1, unknownRules, {})["v4"]) == std::vector<std::string>{"hook_not_measured"}));
    const auto lostBoth = reasons(tg::checkTarget(v1, emptied, withGate(goneV - 1, goneV + 1), {})["v4"]);
    const auto ih = std::find(lostBoth.begin(), lostBoth.end(), "hook_not_measured"), ig = std::find(lostBoth.begin(), lostBoth.end(), "gate_term_not_measured");
    TG_CHECK(ih != lostBoth.end() && ig != lostBoth.end() && ih < ig);
    // range, parse and fault_rise give a count whenever the rules configure them; leaving them out is the
    // not_configured case below. Every reason has a row in a measured check.
    TG_CHECK(ok["v4"]["gate"].size() == tg::gateReasons().size());
    // Unconfigured gates: not_configured, no refusal.
    const auto bare = rules(passingTerms(v1));
    const Json loose = tg::checkTarget(v1, v1, bare, hooked(v1));
    TG_CHECK(loose["verdict"].asString() == "PASS");
    for (const char* g : {"range", "parse", "gate_term", "fault_rise"})
        TG_CHECK(row(loose["v4"], g)["status"].asString() == "not_configured");
    // AC-3: v1 rows, target score and editGates keep not_measured.
    TG_CHECK(row(loose["v1"], "range")["status"].asString() == "not_measured");
    TG_CHECK(row(tg::scoreTarget(v1, bare, {})["song"], "range")["status"].asString() == "not_measured");
    TG_CHECK(gateStatus(tg::editGates(v1, v1, full)["gate"], "hook") == "not_measured");
    TG_CHECK(tg::scoreTarget(v1, full, {}).dump() == tg::scoreTarget(v1, full, {}).dump());
    return 0;
}

MG_TEST_MAIN_ARGS(v4_target_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "rules") failed = rulesCase();
    if (wanted == "term_shapes") failed = termShapesCase();
    if (wanted == "families") failed = familiesCase();
    if (wanted == "threshold") failed = thresholdCase();
    if (wanted == "genres") failed = genresCase();
    if (wanted == "gate") failed = gateCase();
    if (wanted == "blocks") failed = blocksCase();
    if (wanted == "clash") failed = clashCase();
    if (wanted == "wrong_chord") failed = wrongChordCase();
    if (wanted == "clutter") failed = clutterCase();
    if (wanted == "stab") failed = stabCase();
    if (wanted == "hook") failed = hookCase();
    if (wanted == "range_parent") failed = rangeParentCase();
    if (wanted == "range_bounds") failed = rangeBoundsCase();
    if (wanted == "credited") failed = creditedCase();
    if (wanted == "not_measured") failed = notMeasuredCase();
    if (wanted == "gate_matching" && argc > 2) failed = gateMatchingCase(argv[2]);
    if (failed == 0) std::printf("v4_target_check %s: OK\n", wanted.c_str());
    return failed;
}
