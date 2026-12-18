// MG-3607: chart identity check (specs/3607-mg-3607-identity-check). Cases:
//   core - synthetic MIDI written here note by note (exact ticks, no looseness): acceptance (a) pitch-only edit away
//          from the anchors passes, (b) an anchor pitch edit fails at its tick, (c) onset and release shifts, attack
//          added, deleted, split, merged, a same-count substitution and a lane reassignment fail with their kinds,
//          (d) linked returns keep their own proofs and fail together, (e) outside-span bytes; the union and
//          intersection of overlapping phrases, controls, conductor, unknown checks and anchors, determinism, a changed
//          scored metric set and an unmeasurable side (T011), a quote-role phrase (T012).
//   mcp  - the MCP tool chart.identity_check returns the core object for the committed chart fixtures
//          (tests/fixtures/chart/identity), and bad input is a typed error.
// Argument 1 is the case, argument 2 the fixture folder (tests/fixtures/chart/identity). Reads only.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart_identity.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_identity_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct N {
    int on, off, pitch, vel;
};
struct Track {
    std::string name;
    int ch = 0;
    std::vector<N> notes;
    std::vector<std::pair<int, std::vector<std::uint8_t>>> other;  // tick, channel message bytes
};
using SongT = std::vector<Track>;

void var(std::vector<std::uint8_t>& o, std::uint32_t v) {
    std::uint8_t buf[5];
    int n = 0;
    buf[n++] = v & 0x7F;
    while (v >>= 7) buf[n++] = static_cast<std::uint8_t>((v & 0x7F) | 0x80);
    while (n) o.push_back(buf[--n]);
}
void be32(std::vector<std::uint8_t>& o, std::uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) o.push_back(static_cast<std::uint8_t>(v >> s));
}

// A plain format-1 writer for the test only: conductor track with one tempo, then one named track per lane.
std::vector<std::uint8_t> smf(const SongT& song, std::uint32_t tempo = 500000) {
    std::vector<std::uint8_t> out = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1};
    out.push_back(0);
    out.push_back(static_cast<std::uint8_t>(song.size() + 1));
    out.push_back(0x01);
    out.push_back(0xE0);  // 480
    auto chunk = [&](const std::vector<std::uint8_t>& body) {
        out.insert(out.end(), {'M', 'T', 'r', 'k'});
        be32(out, static_cast<std::uint32_t>(body.size()));
        out.insert(out.end(), body.begin(), body.end());
    };
    chunk({0, 0xFF, 0x51, 3, static_cast<std::uint8_t>(tempo >> 16), static_cast<std::uint8_t>(tempo >> 8), static_cast<std::uint8_t>(tempo),
           0, 0xFF, 0x2F, 0});
    for (const auto& t : song) {
        std::vector<std::tuple<int, int, std::vector<std::uint8_t>>> ev;  // tick, order (offs first), bytes
        for (const auto& n : t.notes) {
            ev.push_back({n.on, 1, {static_cast<std::uint8_t>(0x90 | t.ch), static_cast<std::uint8_t>(n.pitch), static_cast<std::uint8_t>(n.vel)}});
            ev.push_back({n.off, 0, {static_cast<std::uint8_t>(0x80 | t.ch), static_cast<std::uint8_t>(n.pitch), 0}});
        }
        for (const auto& [tick, bytes] : t.other) ev.push_back({tick, 2, bytes});
        std::stable_sort(ev.begin(), ev.end(), [](const auto& a, const auto& b) {
            return std::make_pair(std::get<0>(a), std::get<1>(a)) < std::make_pair(std::get<0>(b), std::get<1>(b));
        });
        std::vector<std::uint8_t> body = {0, 0xFF, 0x03, static_cast<std::uint8_t>(t.name.size())};
        body.insert(body.end(), t.name.begin(), t.name.end());
        int now = 0;
        for (const auto& [tick, order, bytes] : ev) {
            var(body, static_cast<std::uint32_t>(tick - now));
            now = tick;
            body.insert(body.end(), bytes.begin(), bytes.end());
        }
        body.insert(body.end(), {0, 0xFF, 0x2F, 0});
        chunk(body);
    }
    return out;
}

// Two statements of an original hook (the second a linked return 3840 ticks later), a horn unison, a guitar answer,
// bass with kick.
SongT parentSong() {
    SongT s(5);
    s[0] = {"Lead", 0, {}, {}};
    s[1] = {"Horn", 1, {}, {}};
    s[2] = {"Guitar", 2, {}, {}};
    s[3] = {"Bass", 3, {{0, 400, 33, 90}, {960, 1360, 40, 90}, {3840, 4240, 33, 90}, {4800, 5200, 40, 90}}, {}};
    s[4] = {"Kick", 9, {{0, 120, 36, 110}, {960, 1080, 36, 110}, {3840, 3960, 36, 110}, {4800, 4920, 36, 110}}, {}};
    const int hook[7][2] = {{0, 69}, {480, 73}, {960, 76}, {1440, 74}, {1920, 71}, {2400, 69}, {2880, 67}};
    for (int r : {0, 3840}) {
        for (const auto& h : hook) s[0].notes.push_back({r + h[0], r + h[0] + 240, h[1], 100});
        s[1].notes.push_back({r + 480, r + 720, 73, 90});
        s[2].notes.push_back({r + 3360, r + 3480, 64, 80});
    }
    return s;
}

Json phraseJson(const std::string& id, int r) {
    auto a = [](const char* kind, int tick) { return Json(JsonObject{{"kind", kind}, {"tick", tick}}); };
    Json anchors = Json::array();
    anchors.push(a("motif_head", r));
    anchors.push(a("entry", r));
    anchors.push(a("exit", r + 2880));
    anchors.push(JsonObject{{"kind", "unison"}, {"tick", r + 480}, {"with_lane", "Horn"}});
    anchors.push(JsonObject{{"kind", "kick_bass"}, {"lane", "Bass"}, {"tick", r}, {"with_lane", "Kick"}});
    anchors.push(JsonObject{{"kind", "handoff"}, {"tick", r + 2880}, {"with_lane", "Guitar"}, {"with_tick", r + 3360}});
    return JsonObject{{"id", id}, {"lane", "Lead"}, {"start", r}, {"end", r + 3840}, {"link", "hook"}, {"anchors", anchors}};
}

Json anchorsJson() {
    Json phrases = Json::array();
    phrases.push(phraseJson("hook-1", 0));
    phrases.push(phraseJson("hook-2", 3840));
    return JsonObject{{"schema", kIdentityAnchorsSchema}, {"phrases", phrases}};
}

Json run(const SongT& parent, const SongT& candidate, const Json& anchors, std::uint32_t tempo = 500000, std::uint32_t parentTempo = 500000) {
    auto a = identityAnchorsFromJson(anchors);
    if (!a.ok()) {
        std::printf("chart_identity_check: anchors refused: %s\n", a.error().message.c_str());
        return Json();
    }
    IdentityInput p{"midi", "p", smf(parent, parentTempo)}, c{"midi", "c", smf(candidate, tempo)};
    Json real = checkIdentity(p, c, a.value());
    // Owner decision 128: only attacks and denominators decide the verdict ("verdict"). The cases below also read the
    // reported checks: "status" and "first_failure" of this view take every check the anchors name (all by default).
    Json view = real;
    view["verdict"] = real["status"];
    view["verdict_exit"] = identityExitCode(real);
    std::set<std::string> names;
    if (anchors.contains("required"))
        for (const auto& r : anchors["required"].asArray()) names.insert(r.asString());
    else
        for (const auto& k : identityChecks()) names.insert(k);
    auto rank = [](const std::string& s) { return s == "fail" ? 2 : s == "unknown" ? 1 : 0; };
    std::string status = "pass";
    for (const auto& n : names) {
        std::string st = "unknown";
        for (const auto& ck : real["checks"].asArray())
            if (ck["name"].asString() == n) st = ck["status"].asString();
        if (rank(st) > rank(status)) status = st;
    }
    view["status"] = status;
    const Json& adv = real["report_only"]["first"];
    if (adv.isObject() && names.count(adv["check"].asString()) &&
        (real["first_failure"].size() == 0 || adv["tick"].asInt() < real["first_failure"]["tick"].asInt()))
        view["first_failure"] = adv;
    if (real["status"].asString() == "fail" && !identityCheckBlocks(real["first_failure"]["check"].asString())) {
        std::printf("chart_identity_check: a report-only check blocked\n");
        return Json();
    }
    return view;
}

N* find(SongT& s, int lane, int on) {
    for (auto& n : s[static_cast<std::size_t>(lane)].notes)
        if (n.on == on) return &n;
    return nullptr;
}

const Json* phrase(const Json& r, const std::string& id) {
    for (const auto& p : r["phrases"].asArray())
        if (p["id"].asString() == id) return &p;
    return nullptr;
}
const Json* lane(const Json& r, const std::string& name) {
    for (const auto& l : r["lanes"].asArray())
        if (l["lane"].asString() == name) return &l;
    return nullptr;
}

// One failing edit: the verdict, check, lane, tick and kind of the first failure.
int expectFail(const char* what, const SongT& cand, const std::string& check, const std::string& laneName, int tick, const std::string& kind,
               const Json& anchors = anchorsJson()) {
    const Json r = run(parentSong(), cand, anchors);
    const Json& f = r["first_failure"];
    const bool blocks = identityCheckBlocks(check);  // decision 128: the rest is reported, the verdict passes
    const bool ok = r["status"].asString() == "fail" && f["check"].asString() == check && f["lane"].asString() == laneName &&
                    f["tick"].asInt() == tick && f["kind"].asString() == kind && r["verdict_exit"].asInt() == (blocks ? 5 : 0);
    std::printf("chart_identity_check: %-28s -> %s %s %s tick %lld %s\n", what, r["status"].asString().c_str(), f["check"].asString().c_str(),
                f["lane"].asString().c_str(), static_cast<long long>(f["tick"].asInt()), f["kind"].asString().c_str());
    if (!ok) std::printf("chart_identity_check: FAIL %s: wanted %s %s %d %s\n%s", what, check.c_str(), laneName.c_str(), tick, kind.c_str(),
                         r["text"].asString().c_str());
    return ok ? 0 : 1;
}

int caseCore() {
    // Identity with itself, and determinism.
    {
        const Json r = run(parentSong(), parentSong(), anchorsJson());
        if (r["status"].asString() != "pass") std::printf("%s\n", r["text"].asString().c_str());
        CK(r["status"].asString() == "pass");
        CK(r["first_failure"].isObject() && r["first_failure"].size() == 0);
        CK(r.dump() == run(parentSong(), parentSong(), anchorsJson()).dump());
        CK(r["phrases"].size() == 2 && r["links"].size() == 1);
        for (const auto& p : r["phrases"].asArray()) CK(p["anchors"].size() == 6);
    }
    // (a) a pitch-only lead edit away from the anchors, in both returns: pass, outside bytes equal, the same edit.
    {
        SongT c = parentSong();
        find(c, 0, 1920)->pitch = 72;
        find(c, 0, 1920 + 3840)->pitch = 72;
        const Json r = run(parentSong(), c, anchorsJson());
        std::printf("chart_identity_check: (a) pitch-only edit -> %s\n", r["status"].asString().c_str());
        CK(r["status"].asString() == "pass" && identityExitCode(r) == 0);
        CK((*lane(r, "Lead"))["pitch_changes"].asInt() == 2);
        CK((*phrase(r, "hook-1"))["pitch_changes"].asInt() == 1);
        for (const auto& l : r["lanes"].asArray())
            CK(l["outside"]["parent_sha256"] == l["outside"]["candidate_sha256"] && l["outside"]["status"].asString() == "pass");
        CK(r["links"].asArray()[0]["same_edit"].asBool());
        CK((*phrase(r, "hook-1"))["parent_sha256"].asString() != (*phrase(r, "hook-1"))["candidate_sha256"].asString());
        // a pitch edit in one return only still passes; same_edit is information only
        SongT one = parentSong();
        find(one, 0, 1920)->pitch = 72;
        const Json r1 = run(parentSong(), one, anchorsJson());
        CK(r1["status"].asString() == "pass" && !r1["links"].asArray()[0]["same_edit"].asBool());
    }
    // (b) an anchor pitch edit fails and names that tick with before and after.
    {
        SongT c = parentSong();
        find(c, 0, 480)->pitch = 74;
        if (expectFail("(b) anchor pitch", c, "anchors", "Lead", 480, "anchor.changed")) return 1;
        const Json r = run(parentSong(), c, anchorsJson());
        CK(r["first_failure"]["before"]["pitch"].asInt() == 73 && r["first_failure"]["after"]["pitch"].asInt() == 74);
        CK(r["first_failure"]["phrase"].asString() == "hook-1");
        // an anchor's second event (the bass of kick_bass) is protected too
        SongT b = parentSong();
        find(b, 3, 0)->pitch = 35;
        if (expectFail("(b) kick-bass bass pitch", b, "anchors", "Bass", 0, "anchor.changed")) return 1;
    }
    // (c) onset and release shifts, attack add, delete, split, merge, substitution and lane reassignment.
    {
        SongT c = parentSong();
        find(c, 0, 2400)->on = 2420;
        if (expectFail("(c) onset shift", c, "timing", "Lead", 2400, "onset_shift_too_far")) return 1;
        c = parentSong();
        find(c, 0, 2400)->off = 2600;
        if (expectFail("(c) release shift", c, "timing", "Lead", 2400, "release_shift")) return 1;
        c = parentSong();
        c[0].notes.push_back({3600, 3700, 60, 100});
        if (expectFail("(c) attack added", c, "attacks", "Lead", 3600, "attack_added")) return 1;
        c = parentSong();
        c[0].notes.erase(c[0].notes.begin() + 3);  // 1440
        if (expectFail("(c) attack deleted", c, "attacks", "Lead", 1440, "attack_deleted")) return 1;
        c = parentSong();
        find(c, 0, 2400)->off = 2520;
        c[0].notes.push_back({2520, 2640, 69, 100});
        if (expectFail("(c) attack split", c, "attacks", "Lead", 2400, "attack_split")) return 1;
        c = parentSong();
        find(c, 0, 1920)->off = 2640;
        c[0].notes.erase(c[0].notes.begin() + 5);  // 2400
        if (expectFail("(c) attack merged", c, "attacks", "Lead", 1920, "attack_merged")) return 1;
        c = parentSong();  // same count: one attack removed, another duplicated an octave up
        c[0].notes.erase(c[0].notes.begin() + 3);
        c[0].notes.push_back({1920, 2160, 83, 100});
        if (expectFail("(c) same-count substitution", c, "attacks", "Lead", 1440, "substitution")) return 1;
        c = parentSong();
        c[1].notes.push_back(*find(c, 0, 960));
        c[0].notes.erase(c[0].notes.begin() + 2);  // 960 moves from Lead to Horn
        if (expectFail("(c) lane reassigned", c, "attacks", "Horn", 960, "lane_reassigned")) return 1;
    }
    // (d) linked returns: only the second return breaks an anchor; each keeps its own proof and the group fails.
    {
        SongT c = parentSong();
        find(c, 0, 3840 + 2880)->pitch = 65;
        const Json r = run(parentSong(), c, anchorsJson());
        CK(r["status"].asString() == "fail");
        CK((*phrase(r, "hook-1"))["status"].asString() == "pass" && (*phrase(r, "hook-2"))["status"].asString() == "fail");
        CK((*phrase(r, "hook-1"))["parent_sha256"].asString() == (*phrase(r, "hook-1"))["candidate_sha256"].asString());
        CK((*phrase(r, "hook-2"))["first_failure"]["tick"].asInt() == 3840 + 2880);
        const Json& g = r["links"].asArray()[0];
        CK(g["status"].asString() == "fail" && g["members"].size() == 2);
        std::printf("chart_identity_check: (d) linked returns -> group %s (hook-1 pass, hook-2 fail)\n", g["status"].asString().c_str());
    }
    // (e) a change outside every phrase fails the outside check; its bytes differ.
    {
        SongT c = parentSong();
        find(c, 3, 960)->pitch = 41;
        if (expectFail("(e) outside span pitch", c, "outside", "Bass", 960, "changed_outside_spans")) return 1;
        const Json r = run(parentSong(), c, anchorsJson());
        const Json& o = (*lane(r, "Bass"))["outside"];
        CK(o["parent_sha256"].asString() != o["candidate_sha256"].asString());
        CK((*lane(r, "Lead"))["status"].asString() == "pass");
        SongT v = parentSong();  // a velocity edit inside a pitch-only phrase is not authorised
        find(v, 0, 1920)->vel = 90;
        if (expectFail("(e) velocity not authorised", v, "outside", "Lead", 1920, "field_not_authorised")) return 1;
    }
    // Overlapping phrases: the allowed fields are the intersection, the anchors the union.
    {
        Json an = anchorsJson();
        an["phrases"].push(JsonObject{{"id", "vel"}, {"lane", "Lead"}, {"start", 2000}, {"end", 3000}, {"fields", Json(JsonArray{Json("velocity")})}});
        SongT c = parentSong();
        find(c, 0, 2400)->pitch = 70;
        if (expectFail("overlap intersection", c, "outside", "Lead", 2400, "field_not_authorised", an)) return 1;
        const Json r = run(parentSong(), c, an);
        CK((*phrase(r, "hook-1"))["overlaps"].size() == 1 && (*phrase(r, "hook-1"))["checks"]["fields"].asString() == "fail");
        Json un = anchorsJson();
        un["phrases"].push(JsonObject{{"id", "inner"}, {"lane", "Lead"}, {"start", 2000}, {"end", 3000},
                                      {"anchors", Json(JsonArray{Json(JsonObject{{"kind", "motif_head"}, {"tick", 2400}})})}});
        if (expectFail("overlap union", c, "anchors", "Lead", 2400, "anchor.changed", un)) return 1;
        const Json u = run(parentSong(), c, un);
        CK((*phrase(u, "hook-1"))["checks"]["fields"].asString() == "fail");  // protected by inner's anchor
    }
    // Controls and conductor.
    {
        SongT c = parentSong();
        c[0].other.push_back({100, {0xB0, 1, 64}});
        if (expectFail("controls", c, "controls", "Lead", 100, "control_changed")) return 1;
        const Json r = run(parentSong(), parentSong(), anchorsJson(), 600000);
        CK(r["status"].asString() == "fail" && r["first_failure"]["check"].asString() == "conductor");
    }
    // Unknown never passes: an unknown required check, an unresolved anchor, an unknown anchor kind, an unknown lane.
    {
        Json an = anchorsJson();
        an["required"] = Json(JsonArray{Json("attacks"), Json("harmony_of_the_spheres")});  // not a check of these rules
        Json r = run(parentSong(), parentSong(), an);
        CK(r["status"].asString() == "unknown" && r["verdict"].asString() == "unknown" && r["verdict_exit"].asInt() == 7);
        Json bad = anchorsJson();
        bad["phrases"].mutArray()[0]["anchors"].push(JsonObject{{"kind", "motif_head"}, {"tick", 100}});
        r = run(parentSong(), parentSong(), bad);
        CK(r["status"].asString() == "unknown");
        Json kind = anchorsJson();
        kind["phrases"].mutArray()[0]["anchors"].push(JsonObject{{"kind", "band_stop"}, {"tick", 0}});
        r = run(parentSong(), parentSong(), kind);
        CK(r["status"].asString() == "unknown");
        Json entry = anchorsJson();
        entry["phrases"].mutArray()[0]["anchors"].push(JsonObject{{"kind", "entry"}, {"tick", 480}});
        CK(run(parentSong(), parentSong(), entry)["status"].asString() == "unknown");
        Json ln = anchorsJson();
        ln["phrases"].mutArray()[1]["lane"] = "Tuba";
        CK(run(parentSong(), parentSong(), ln)["status"].asString() == "unknown");
        // a failure outranks unknown
        SongT c = parentSong();
        find(c, 0, 480)->pitch = 74;
        CK(run(parentSong(), c, bad)["status"].asString() == "fail");
        // checks not required do not decide the verdict
        Json some = anchorsJson();
        some["required"] = Json(JsonArray{Json("attacks"), Json("timing")});
        CK(run(parentSong(), c, some)["status"].asString() == "pass");
    }
    // Lead 12-16 (song 063): a doubling layer in any lane keeps its intervals and its octave relation to the lane it doubles.
    {
        auto layered = [] {
            SongT s = parentSong();
            Track layer{"Layer", 7, {}, {}};
            for (int r : {0, 3840}) layer.notes.push_back({r + 480, r + 720, 61, 80});  // an octave under the horn
            s.push_back(layer);
            return s;
        };
        Json a = anchorsJson();
        for (int r : {0, 3840})
            a["phrases"].mutArray().push_back(Json(JsonObject{{"id", "layer-" + std::to_string(r)}, {"lane", "Layer"}, {"start", r + 400},
                                                              {"end", r + 800}, {"role", "doubling"}, {"doubles", "Horn"}}));
        CK(run(layered(), layered(), a)["status"].asString() == "pass");
        for (int shift : {-12, -24, 12}) {
            SongT c = layered();
            for (auto& n : c[5].notes) n.pitch += shift;
            const Json r = run(layered(), c, a);
            const Json& f = r["first_failure"];
            std::printf("chart_identity_check: doubling layer %+d -> %s %s %s tick %lld\n", shift, r["status"].asString().c_str(),
                        f["kind"].asString().c_str(), f["lane"].asString().c_str(), static_cast<long long>(f["tick"].asInt()));
            CK(r["status"].asString() == "fail" && f["kind"].asString() == "hook.doubling_changed" && f["lane"].asString() == "Layer" &&
               f["tick"].asInt() == 480 && f["expected_interval"].asInt() == -12 && f["actual_interval"].asInt() == -12 + shift);
        }
        Json bad = a;
        bad["phrases"].mutArray()[2]["doubles"] = "Tuba";
        CK(run(layered(), layered(), bad)["status"].asString() == "unknown");
    }
    // Owner decision 112: hook occurrences and answers keep their interval sequence and doublings.
    {
        Json roles = anchorsJson();
        for (auto& ph : roles["phrases"].mutArray()) {
            ph["role"] = "hook";
            ph["anchors"] = Json::array();  // the interval rule alone
        }
        CK(run(parentSong(), parentSong(), roles)["status"].asString() == "pass");
        SongT c = parentSong();
        find(c, 0, 1920 + 3840)->pitch = 72;  // the hook's -3 step becomes -2 in the second occurrence
        if (expectFail("hook interval", c, "anchors", "Lead", 5760, "hook.interval_changed", roles)) return 1;
        Json r = run(parentSong(), c, roles);
        const Json& f = r["first_failure"];
        CK(f["occurrence"].asString() == "hook 2" && f["index"].asInt() == 4 && f["expected_interval"].asInt() == -3 &&
           f["actual_interval"].asInt() == -2);
        CK((*phrase(r, "hook-1"))["status"].asString() == "pass" && (*phrase(r, "hook-1"))["occurrence"].asString() == "hook 1");
        SongT d = parentSong();
        find(d, 1, 480 + 3840)->pitch = 61;  // the horn's unison drops an octave
        if (expectFail("hook doubling", d, "anchors", "Horn", 4320, "hook.doubling_changed", roles)) return 1;
        r = run(parentSong(), d, roles);
        CK(r["first_failure"]["expected_interval"].asInt() == 0 && r["first_failure"]["actual_interval"].asInt() == -12);
        CK((*phrase(r, "hook-1"))["doublings"].asInt() == 3);  // bass A1 and E2 three octaves under the lead, the horn unison
        Json ans = roles;
        ans["phrases"].mutArray()[1]["role"] = "answer";
        r = run(parentSong(), c, ans);
        CK(r["first_failure"]["occurrence"].asString() == "answer 1");
        Json bad = roles;
        bad["phrases"].mutArray()[0]["role"] = "chorus";
        CK(!identityAnchorsFromJson(bad).ok());
    }
    // Owner decision 111: backing notes may move a half step to an in-key chord tone; missing data is unknown.
    {
        auto withKeys = [] {
            SongT s = parentSong();
            s.push_back({"Keys", 4, {{1000, 1200, 66, 70}, {2000, 2200, 72, 70}}, {}});
            return s;
        };
        auto harmonyAnchors = [](int chordEnd) {
            Json a = anchorsJson();
            a["lead"] = "Lead";
            a["backing_repitch"] = true;
            Json tones = Json(JsonArray{Json(9), Json(1), Json(4), Json(7)});
            Json scale = Json(JsonArray{Json(9), Json(11), Json(1), Json(2), Json(4), Json(6), Json(7)});
            a["riffs"] = Json::array();  // decision 127: no riffs declared in this song
            a["harmony"] = JsonObject{{"scale", scale},
                                      {"chords", Json(JsonArray{Json(JsonObject{{"name", "A7"}, {"start", 0}, {"end", chordEnd}, {"tones", tones}})})}};
            return a;
        };
        auto one = [&](int on, int pitch) {
            SongT s = withKeys();
            find(s, 5, on)->pitch = pitch;
            return s;
        };
        auto runK = [&](const SongT& c, const Json& a) { return run(withKeys(), c, a); };
        SongT ok = withKeys();
        find(ok, 5, 1000)->pitch = 67;
        find(ok, 5, 2000)->pitch = 73;
        Json r = runK(ok, harmonyAnchors(7680));
        std::printf("chart_identity_check: backing half steps to chord tones -> %s\n", r["status"].asString().c_str());
        CK(r["status"].asString() == "pass" && (*lane(r, "Keys"))["backing_repitches"].asInt() == 2);
        CK(runK(ok, anchorsJson())["first_failure"]["check"].asString() == "outside");  // not authorised without the rule
        struct Bad {
            int on, pitch;
            const char* kind;
        };
        for (const Bad& b : {Bad{1000, 68, "repitch_too_far"}, Bad{1000, 65, "repitch_out_of_key"}, Bad{2000, 71, "repitch_against_chord"}}) {
            r = runK(one(b.on, b.pitch), harmonyAnchors(7680));
            const Json& f = r["first_failure"];
            std::printf("chart_identity_check: backing %d -> %d: %s %s chord %s\n", b.on, b.pitch, r["status"].asString().c_str(),
                        f["kind"].asString().c_str(), f["chord"]["name"].asString().c_str());
            CK(r["status"].asString() == "fail" && f["check"].asString() == "harmony" && f["kind"].asString() == b.kind &&
               f["lane"].asString() == "Keys" && f["tick"].asInt() == b.on && f["chord"]["name"].asString() == "A7" &&
               f["after"]["pitch"].asInt() == b.pitch);
        }
        Json none = harmonyAnchors(7680);
        none.mutObject().erase("harmony");
        CK(runK(withKeys(), none)["status"].asString() == "unknown");
        CK(runK(one(2000, 73), harmonyAnchors(1500))["status"].asString() == "unknown");  // no chord covers tick 2000
        SongT v = withKeys();
        find(v, 5, 1000)->vel = 60;
        CK(runK(v, harmonyAnchors(7680))["first_failure"]["kind"].asString() == "changed_outside_spans");
        SongT k = withKeys();
        find(k, 4, 960)->pitch = 37;  // a drum note is never a backing re-pitch
        CK(runK(k, harmonyAnchors(7680))["first_failure"]["lane"].asString() == "Kick");
        // Owner decision 127: backing riffs keep contour, repeat consistency and octave; their locations are required.
        auto withRiff = [] {
            SongT s = parentSong();
            Track riff{"Riff", 6, {}, {}};
            for (int r : {0, 3840})
                for (const auto& [on, pitch] : std::vector<std::pair<int, int>>{{100, 49}, {580, 50}, {1060, 52}, {1540, 50}})
                    riff.notes.push_back({r + on, r + on + 200, pitch, 80});
            s.push_back(riff);
            return s;
        };
        auto riffAnchors = [&] {
            Json a = harmonyAnchors(7680);
            Json occ = Json(JsonArray{Json(JsonObject{{"start", 0}, {"end", 3840}}), Json(JsonObject{{"start", 3840}, {"end", 7680}})});
            a["riffs"] = Json(JsonArray{Json(JsonObject{{"id", "pocket"}, {"lane", "Riff"}, {"occurrences", occ}})});
            return a;
        };
        auto riffEdit = [&](int pos, int pitch, bool both) {
            SongT s = withRiff();
            const int ons[4] = {100, 580, 1060, 1540};
            for (int r : {0, 3840})
                if (both || r == 3840) find(s, 5, r + ons[pos])->pitch = pitch;
            return s;
        };
        auto expectRiff = [&](const char* what, const SongT& c, const char* rule, int occurrence, int tick) {
            const Json rr = run(withRiff(), c, riffAnchors());
            const Json& f = rr["first_failure"];
            std::printf("chart_identity_check: riff %-24s -> %s %s occurrence %lld tick %lld\n", what, rr["status"].asString().c_str(),
                        f["kind"].asString().c_str(), static_cast<long long>(f["occurrence"].asInt()), static_cast<long long>(f["tick"].asInt()));
            return rr["status"].asString() == "fail" && f["check"].asString() == "harmony" && f["kind"].asString() == rule &&
                   f["riff"].asString() == "pocket" && f["occurrence"].asInt() == occurrence && f["tick"].asInt() == tick;
        };
        r = run(withRiff(), riffEdit(3, 49, true), riffAnchors());
        std::printf("chart_identity_check: riff same half step in every repeat -> %s\n", r["status"].asString().c_str());
        CK(r["status"].asString() == "pass" && r["riffs"].asArray()[0]["status"].asString() == "pass");
        CK(expectRiff("one repeat only", riffEdit(3, 49, false), "riff_repeat_inconsistent", 2, 3840 + 1540));
        CK(expectRiff("direction flip", riffEdit(1, 49, true), "riff_contour_flipped", 1, 580));
        CK(expectRiff("octave change", riffEdit(2, 64, true), "riff_octave_changed", 1, 1060));
        CK(run(withRiff(), riffEdit(3, 49, true), harmonyAnchors(7680))["status"].asString() == "pass");  // undeclared riff: notes alone
        Json noRiffs = riffAnchors();
        noRiffs.mutObject().erase("riffs");
        CK(run(withRiff(), withRiff(), noRiffs)["status"].asString() == "unknown");
        Json noLead = harmonyAnchors(7680);
        noLead.mutObject().erase("lead");
        CK(!identityAnchorsFromJson(noLead).ok());
    }
    // Owner decision 114: onset nudges of at most 15.0 ms outside hook and answer phrases.
    {
        Json nudge = anchorsJson();
        nudge["onset_nudge"] = true;
        auto shifted = [](int lane, int on, int by, bool moveRelease) {
            SongT s = parentSong();
            N* n = find(s, lane, on);
            n->on += by;
            if (moveRelease) n->off += by;
            return s;
        };
        // At 480000 us per quarter one tick is exactly 1 ms; at 483200 the same 15 ticks are 15.1 ms.
        Json r = run(parentSong(), shifted(3, 960, 15, true), nudge, 480000, 480000);
        std::printf("chart_identity_check: nudge 15.0 ms -> %s\n", r["status"].asString().c_str());
        CK(r["status"].asString() == "pass" && (*lane(r, "Bass"))["onset_nudges"].asInt() == 1);
        CK(run(parentSong(), shifted(3, 960, 15, false), nudge, 480000, 480000)["status"].asString() == "pass");  // release kept
        r = run(parentSong(), shifted(3, 960, 15, true), nudge, 483200, 483200);
        const Json& f = r["first_failure"];
        std::printf("chart_identity_check: nudge 15.1 ms -> %s %s %s ms\n", r["status"].asString().c_str(), f["kind"].asString().c_str(),
                    f["shift_ms"].dump().c_str());
        CK(r["status"].asString() == "fail" && f["check"].asString() == "timing" && f["kind"].asString() == "onset_shift_too_far" &&
           f["lane"].asString() == "Bass" && f["tick"].asInt() == 960 && f["shift_ms"].asDouble() == 15.1);
        // decision 128: an onset move pairs as the same event whether or not onset_nudge is set; it never blocks
        CK(run(parentSong(), shifted(3, 960, 15, true), anchorsJson(), 480000, 480000)["verdict"].asString() == "pass");
        // a nudge in a hook phrase fails (zero shift there)
        Json hooks = nudge;
        for (auto& ph : hooks["phrases"].mutArray()) {
            ph["role"] = "hook";
            ph["anchors"] = Json::array();
        }
        r = run(parentSong(), shifted(0, 1920, 5, true), hooks, 480000, 480000);
        CK(r["status"].asString() == "fail" && r["first_failure"]["kind"].asString() == "onset_shift_in_hook" && r["first_failure"]["tick"].asInt() == 1920);
        CK(run(parentSong(), shifted(0, 1920, 5, true), nudge, 480000, 480000)["status"].asString() == "pass");  // not a hook phrase
        // crossing a beat slot, and a new overlap with a locked (anchor) note
        auto withPad = [] {
            SongT s = parentSong();
            s.push_back({"Pad", 5, {{1000, 1195, 60, 70}, {1190, 1195, 62, 70}, {1200, 1400, 64, 70}}, {}});
            return s;
        };
        Json pad = nudge;
        pad["phrases"].push(JsonObject{{"id", "pad"}, {"lane", "Pad"}, {"start", 1200}, {"end", 1500},
                                       {"anchors", Json(JsonArray{Json(JsonObject{{"kind", "motif_head"}, {"tick", 1200}})})}});
        CK(run(withPad(), withPad(), pad, 480000, 480000)["status"].asString() == "pass");
        SongT x = withPad();
        find(x, 5, 1190)->on = 1205;  // slot 2 -> slot 3
        find(x, 5, 1205)->off = 1210;
        r = run(withPad(), x, pad, 480000, 480000);
        CK(r["status"].asString() == "fail" && r["first_failure"]["kind"].asString() == "beat_slot_crossed" && r["first_failure"]["lane"].asString() == "Pad");
        SongT o = withPad();
        N* n = find(o, 5, 1000);
        n->on = 1010;
        n->off = 1205;  // now overlaps the locked 1200 attack
        r = run(withPad(), o, pad, 480000, 480000);
        std::printf("chart_identity_check: nudge into a locked note -> %s %s\n", r["status"].asString().c_str(),
                    r["first_failure"]["kind"].asString().c_str());
        CK(r["status"].asString() == "fail" && r["first_failure"]["kind"].asString() == "overlap_with_locked" && r["first_failure"]["tick"].asInt() == 1000);
    }
    // T011 (SC-13, decision 128): a changed scored metric set blocks (exit 5) even when every attack is kept. A program
    // change on the lead (a report-only control) takes the lead's melody metrics out of the known set.
    {
        SongT c = parentSong();
        c[0].other.push_back({0, {0xC0, 0}});
        const Json r = run(parentSong(), c, anchorsJson());
        std::printf("chart_identity_check: T011 metric set changed -> %s exit %lld %s %s\n", r["verdict"].asString().c_str(),
                    static_cast<long long>(r["verdict_exit"].asInt()), r["first_failure"]["check"].asString().c_str(),
                    r["first_failure"]["kind"].asString().c_str());
        CK(r["verdict"].asString() == "fail" && r["verdict_exit"].asInt() == 5);
        CK(r["first_failure"]["check"].asString() == "denominators" && r["first_failure"]["kind"].asString() == "metric_set_changed");
        CK(r["denominators"]["status"].asString() == "fail" && r["denominators"]["lost"].size() > 0 && r["denominators"]["gained"].size() == 0);
        CK(r["denominators"]["parent_known"].asInt() > r["denominators"]["candidate_known"].asInt());
        for (const auto& ck : r["checks"].asArray())
            if (ck["name"].asString() == "attacks") CK(ck["status"].asString() == "pass");
        // the same file on both sides keeps the set: pass
        CK(run(c, c, anchorsJson())["denominators"]["status"].asString() == "pass");
        // a side that cannot be measured is unknown, never pass (exit 7)
        IdentityInput p{"midi", "p", smf(parentSong())}, bad{"midi", "c", {'M', 'T', 'h', 'd', 0, 0}};
        const Json u = checkIdentity(p, bad, identityAnchorsFromJson(anchorsJson()).value());
        std::printf("chart_identity_check: T011 unreadable candidate -> %s exit %d\n", u["status"].asString().c_str(), identityExitCode(u));
        CK(u["status"].asString() == "unknown" && identityExitCode(u) == 7);
        bool denUnknown = false, listed = false;
        for (const auto& ck : u["checks"].asArray())
            if (ck["name"].asString() == "denominators") denUnknown = ck["status"].asString() == "unknown";
        for (const auto& x : u["unknown"].asArray())
            if (x.asString().rfind("denominators: the metric set cannot be measured on the candidate", 0) == 0) listed = true;
        CK(denUnknown && listed);
    }
    // T012 (FR-18): a phrase of role quote, in any lane, is judged like a hook: a changed interval is reported
    // (hook.interval_changed, report-only under decision 128, so the verdict passes).
    {
        Json q = JsonObject{{"schema", kIdentityAnchorsSchema}, {"phrases", Json::array()}};
        q["phrases"].push(JsonObject{{"id", "bass-quote"}, {"lane", "Bass"}, {"start", 0}, {"end", 3840}, {"role", "quote"},
                                     {"anchors", Json::array()}});
        CK(run(parentSong(), parentSong(), q)["status"].asString() == "pass");
        SongT c = parentSong();
        find(c, 3, 960)->pitch = 41;  // the quote's +7 becomes +8
        if (expectFail("T012 quote interval", c, "anchors", "Bass", 960, "hook.interval_changed", q)) return 1;
        const Json r = run(parentSong(), c, q);
        CK(r["first_failure"]["occurrence"].asString() == "quote 1" && r["first_failure"]["expected_interval"].asInt() == 7 &&
           r["first_failure"]["actual_interval"].asInt() == 8);
        CK(r["verdict"].asString() == "pass" && r["verdict_exit"].asInt() == 0);
        // a pitch edit outside the quote's lane leaves the quote passing (the edit is reported as outside, report-only)
        SongT o = parentSong();
        find(o, 2, 3360)->pitch = 65;
        const Json ro = run(parentSong(), o, q);
        CK((*phrase(ro, "bass-quote"))["status"].asString() == "pass" && ro["verdict"].asString() == "pass");
        CK(ro["first_failure"]["check"].asString() == "outside" && ro["first_failure"]["lane"].asString() == "Guitar");
    }
    // Malformed anchors are refused.
    {
        Json x = anchorsJson();
        x["extra"] = 1;
        CK(!identityAnchorsFromJson(x).ok());
        x = anchorsJson();
        x["schema"] = "other";
        CK(!identityAnchorsFromJson(x).ok());
        x = anchorsJson();
        x["phrases"].mutArray()[1]["id"] = "hook-1";
        CK(!identityAnchorsFromJson(x).ok());
        x = anchorsJson();
        x["phrases"].mutArray()[0]["end"] = 0;
        CK(!identityAnchorsFromJson(x).ok());
        x = anchorsJson();
        x["phrases"].mutArray()[0]["anchors"].push(JsonObject{{"kind", "unison"}, {"tick", 0}});
        CK(!identityAnchorsFromJson(x).ok());
    }
    std::printf("chart_identity_check core: OK\n");
    return 0;
}

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

int caseMcp(const fs::path& dir) {
    static const mcp::ToolRegistry registry = mcp::builtinRegistry();
    const mcp::ToolSpec* spec = registry.find("chart.identity_check");
    CK(spec && spec->sideEffect == mcp::SideEffect::ReadOnly);
    const std::string parent = slurp(dir / "parent.mgchart");
    auto anchorsParsed = Json::parse(slurp(dir / "anchors.json"));
    CK(!parent.empty() && anchorsParsed.ok());
    const auto anchors = identityAnchorsFromJson(anchorsParsed.value());
    CK(anchors.ok());
    int compared = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
        if (e.path().extension() != ".mgchart") continue;
        const std::string cand = slurp(e.path());
        mcp::ToolContext ctx;
        Json a = JsonObject{{"parent", parent}, {"candidate", cand}, {"dialect", "funk"}, {"anchors", anchorsParsed.value()}};
        const auto out = registry.call("chart.identity_check", a, ctx);
        CK(out && !out->isError);
        auto p = identityMidiOfChart(parent, Dialect::Funk);
        auto c = identityMidiOfChart(cand, Dialect::Funk);
        CK(p.ok() && c.ok());
        const Json core = checkIdentity({"chart", sha256Hex(parent), p.value()}, {"chart", sha256Hex(cand), c.value()}, anchors.value(), Dialect::Funk);
        CK(out->structured.dump() == core.dump());
        ++compared;
    }
    CK(compared >= 3);
    mcp::ToolContext ctx;
    auto bad = registry.call("chart.identity_check",
                             JsonObject{{"parent", parent}, {"candidate", parent}, {"dialect", "jazz"}, {"anchors", anchorsParsed.value()}}, ctx);
    CK(!bad || bad->isError);
    Json noSchema = anchorsParsed.value();
    noSchema["schema"] = "x";
    bad = registry.call("chart.identity_check", JsonObject{{"parent", parent}, {"candidate", parent}, {"dialect", "funk"}, {"anchors", noSchema}}, ctx);
    CK(!bad || bad->isError);
    std::printf("chart_identity_check: mcp equals the core result on %d charts\n", compared);
    std::printf("chart_identity_check mcp: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_identity_check, int argc, char** argv) {
    const std::string c = argc > 1 ? argv[1] : "";
    if (c == "core") return caseCore();
    if (c == "mcp" && argc > 2) {
        try {
            return caseMcp(pathFromUtf8(argv[2]));
        } catch (const std::exception& e) {
            std::printf("chart_identity_check: FAIL mcp threw: %s\n", e.what());
            return 1;
        }
    }
    std::printf("chart_identity_check: FAIL usage: chart_identity_check core | mcp <fixture-dir>\n");
    return 1;
}
