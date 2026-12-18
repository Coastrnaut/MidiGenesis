// MG-3715: the graded CHART (decision 271, CHART v2 definition) and the v4 pass check on planted songs: the rules file,
// term shapes and the 0.5 floor, family averaging, two synthetic genres with a character gate in one only, every gate
// reason with its in-limit twin, and each located fault family with its exemption. Qt-free.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/v4_target.h"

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
    const Json pass = tg::checkTarget(s, s, rules(full), {});
    TG_CHECK(pass["verdict"].asString() == "PASS" && pass["v4"]["reasons"].size() == 0);
    TG_CHECK(pass.dump() == tg::checkTarget(s, s, rules(full), {}).dump());  // byte-identical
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
    TG_CHECK(sb["chart"].asDouble() == 0.0 && hasReason(sb, "gate_term"));
    TG_CHECK(near(sb["graded"].asDouble(), 1.0));  // GRADED is kept; the gate zeroes CHART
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
    auto reasonsOf = [&](const tg::SongInput& v4, const tg::CheckInputs& in = {}) { return tg::checkTarget(v1, v4, r, in)["v4"]; };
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

}  // namespace

MG_TEST_MAIN_ARGS(v4_target_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "rules") failed = rulesCase();
    if (wanted == "term_shapes") failed = termShapesCase();
    if (wanted == "families") failed = familiesCase();
    if (wanted == "threshold") failed = thresholdCase();
    if (wanted == "genres") failed = genresCase();
    if (wanted == "gate") failed = gateCase();
    if (wanted == "clash") failed = clashCase();
    if (wanted == "wrong_chord") failed = wrongChordCase();
    if (wanted == "clutter") failed = clutterCase();
    if (wanted == "stab") failed = stabCase();
    if (failed == 0) std::printf("v4_target_check %s: OK\n", wanted.c_str());
    return failed;
}
