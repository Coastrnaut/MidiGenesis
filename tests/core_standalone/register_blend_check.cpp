// MG-2396: an intentional same-register blend is allowed in the register diagnosis (extends MG-246 orchestration
// textures). One oracle judges the diagnosis of a planted 4/4 song with collisions in bars 2-5 and a declared
// strings-lead blend over bars 3-4: the product must match it, and three planted diagnoses (declarations ignored, the
// passed MG-246 behaviour; blend allowed outside its bars; blend extended to a third track) must each fail it. With no
// declarations the involved notes equal the metric arrangement.register_collisions' own count. Contract:
// specs/2396-mg-2396-extends-mg-246-orchestration-textures/contracts/register-blend.md. Offline, read only.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/register_blend.h"

using namespace mg;
using namespace mg::orch;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}

constexpr Tick kBar = 1920;  // 4/4 at 480 per beat
Track track(StableId id, const char* name, TrackRole role) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    return t;
}
Note note(StableId id, int bar, int pitch) { return Note{id, static_cast<Tick>(bar - 1) * kBar, 960, pitch, 90}; }

Composition song() {
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    Track strings = track(100, "strings", TrackRole::Strings);
    Track lead = track(101, "lead", TrackRole::Lead);
    Track bass = track(102, "bass", TrackRole::Bass);
    Track drums = track(103, "drums", TrackRole::Drums);
    strings.notes = {note(1, 1, 48), note(2, 2, 60), note(3, 3, 62), note(4, 4, 67), note(5, 5, 70)};
    lead.notes = {note(11, 2, 62), note(12, 3, 63), note(13, 4, 67), note(14, 5, 71)};
    bass.notes = {note(21, 3, 65)};
    drums.notes = {note(31, 3, 63)};
    c.tracks = {strings, lead, bass, drums};
    return c;
}

const char* kDecl = R"([{"tracks":["lead","strings"],"bars":[3,4]}])";

struct Expect {
    int bar;
    const char* a;
    const char* b;
    const char* status;
    int decl;  // -1 for a collision
};
const std::vector<Expect> kExpect = {
    {2, "strings", "lead", "collision", -1}, {3, "strings", "lead", "blend", 0}, {3, "lead", "bass", "collision", -1},
    {4, "strings", "lead", "blend", 0},      {5, "strings", "lead", "collision", -1},
};

using DiagFn = std::function<Result<Json>(const Composition&, const std::vector<BlendDeclaration>&)>;

std::string judge(const DiagFn& diag) {
    const Composition c = song();
    const std::string before = toJson(c).dump();
    auto decl = blendDeclarationsFromJson(Json::parse(kDecl).value());
    if (!decl) return "declarations refused: " + decl.error().code;
    auto rep = diag(c, decl.value());
    if (!rep) return "diagnosis refused: " + rep.error().code;
    if (toJson(c).dump() != before) return "song changed";
    const Json& j = rep.value();
    if (j["schema"].asString() != kRegisterBlendSchema) return "schema";
    const auto& fs = j["findings"].asArray();
    if (fs.size() != kExpect.size()) return "finding count " + std::to_string(fs.size());
    for (std::size_t i = 0; i < fs.size(); ++i) {
        const auto& e = kExpect[i];
        const Json& f = fs[i];
        const std::string at = "finding " + std::to_string(i) + " (bar " + std::to_string(e.bar) + ")";
        if (f["bar"].asInt() != e.bar) return at + ": bar";
        if (f["tracks"].asArray()[0].asString() != e.a || f["tracks"].asArray()[1].asString() != e.b) return at + ": tracks";
        if (f["status"].asString() != e.status) return at + ": status " + f["status"].asString();
        if (e.decl >= 0 && (!f["declaration"].isInt() || f["declaration"].asInt() != e.decl)) return at + ": declaration";
    }
    if (j["collisions"].asInt() != 3 || j["blends"].asInt() != 2) return "counts";
    return "";
}

// Planted: declarations ignored (the passed MG-246 behaviour: every collision flagged).
Result<Json> plantedIgnored(const Composition& c, const std::vector<BlendDeclaration>&) { return registerBlendDiagnosis(c, {}); }
// Planted: the blend allowed in every bar, outside its range.
Result<Json> plantedOutsideBars(const Composition& c, const std::vector<BlendDeclaration>& d) {
    auto wide = d;
    for (auto& b : wide) b.firstBar = b.lastBar = std::nullopt;
    return registerBlendDiagnosis(c, wide);
}
// Planted: the blend extended to any pair that shares one of its tracks.
Result<Json> plantedThirdTrack(const Composition& c, const std::vector<BlendDeclaration>& d) {
    auto rep = registerBlendDiagnosis(c, d);
    if (!rep) return rep;
    Json j = rep.value();
    for (Json& f : j["findings"].mutArray())
        if (f["bar"].asInt() >= 3 && f["bar"].asInt() <= 4) f["status"] = Json("blend");
    return j;
}

int metricInvolved(const Composition& c, double* value) {
    for (const auto& m : analysis::computeMetrics(c))
        if (m.id == "arrangement.register_collisions") {
            *value = m.value;
            return std::stoi(m.explanation.substr(0, m.explanation.find(' ')));
        }
    return -1;
}
}  // namespace

MG_TEST_MAIN(register_blend_check) {
    const std::string real = judge(registerBlendDiagnosis);
    check(real.empty(), "product diagnosis matches the oracle: " + real);

    const Composition c = song();
    // FR-007 text lines.
    {
        auto rep = registerBlendDiagnosis(c, blendDeclarationsFromJson(Json::parse(kDecl).value()).value());
        std::vector<std::string> lines;
        for (const Json& l : rep.value()["lines"].asArray()) lines.push_back(l.asString());
        const std::vector<std::string> want = {"bar 2: strings and lead collide in register (2 notes)",
                                               "bar 3: strings and lead blend in register on purpose (2 notes, declaration 0)",
                                               "bar 3: lead and bass collide in register (2 notes)",
                                               "bar 4: strings and lead blend in register on purpose (2 notes, declaration 0)",
                                               "bar 5: strings and lead collide in register (2 notes)"};
        check(lines == want, "text lines");
    }
    // US1-4: a declaration without bars covers every bar of its pair, never the third track.
    {
        auto rep = registerBlendDiagnosis(c, blendDeclarationsFromJson(Json::parse(R"([{"tracks":["strings","lead"]}])").value()).value());
        check(rep.ok() && rep.value()["blends"].asInt() == 4 && rep.value()["collisions"].asInt() == 1, "no bars: every bar of the pair");
    }
    // Two declarations for one pair: the first that covers the bar is named.
    {
        auto rep = registerBlendDiagnosis(
            c, blendDeclarationsFromJson(Json::parse(R"([{"tracks":["lead","strings"],"bars":[4,4]},{"tracks":["strings","lead"]}])").value()).value());
        const auto& fs = rep.value()["findings"].asArray();
        check(fs[1]["declaration"].asInt() == 1 && fs[3]["declaration"].asInt() == 0, "first covering declaration named");
    }
    // US2: old route equals the metric; the metric is unchanged by declarations.
    {
        double value = -1;
        const int involved = metricInvolved(c, &value);
        auto rep = registerBlendDiagnosis(c, {});
        check(rep.ok() && rep.value()["blends"].asInt() == 0 && rep.value()["collisions"].asInt() == 5, "old route: every collision flagged");
        check(rep.ok() && rep.value()["involved_notes"].asInt() == involved && involved == 9,
              "old route: involved notes equal the metric's count (" + std::to_string(involved) + ")");
        double after = -2;
        (void)registerBlendDiagnosis(c, blendDeclarationsFromJson(Json::parse(kDecl).value()).value());
        metricInvolved(c, &after);
        check(after == value, "metric value unchanged");
    }
    // Edge: fewer than two pitched tracks.
    {
        Composition one;
        one.tracks = {c.tracks[0], c.tracks[3]};
        auto rep = registerBlendDiagnosis(one, {});
        check(rep.ok() && rep.value()["findings"].asArray().empty(), "one pitched track: no findings");
    }
    // US3-2: refusals.
    const std::vector<std::pair<const char*, const char*>> parseBad = {
        {R"({})", "orch.blend.malformed"},
        {R"([{"tracks":["lead"]}])", "orch.blend.malformed"},
        {R"([{"tracks":["lead","strings"],"bars":[0,2]}])", "orch.blend.bars"},
        {R"([{"tracks":["lead","strings"],"bars":[4,3]}])", "orch.blend.bars"},
    };
    for (const auto& [text, code] : parseBad) {
        auto d = blendDeclarationsFromJson(Json::parse(text).value());
        check(!d.ok() && d.error().code == code, std::string("parse refused ") + code + ": " + text);
    }
    const std::vector<std::pair<const char*, const char*>> diagBad = {
        {R"([{"tracks":["lead","piano"]}])", "orch.blend.track"},
        {R"([{"tracks":["lead","drums"]}])", "orch.blend.track"},
        {R"([{"tracks":["lead","lead"]}])", "orch.blend.pair"},
    };
    for (const auto& [text, code] : diagBad) {
        auto rep = registerBlendDiagnosis(c, blendDeclarationsFromJson(Json::parse(text).value()).value());
        check(!rep.ok() && rep.error().code == code, std::string("diagnosis refused ") + code + ": " + text);
    }
    {
        Composition twin = c;
        twin.tracks[2].name = "lead";
        auto rep = registerBlendDiagnosis(twin, blendDeclarationsFromJson(Json::parse(R"([{"tracks":["lead","strings"]}])").value()).value());
        check(!rep.ok() && rep.error().code == "orch.blend.track", "shared track name refused");
    }

    // US3-1: every planted diagnosis fails the same oracle.
    const struct {
        const char* name;
        DiagFn fn;
    } planted[] = {
        {"declarations_ignored", plantedIgnored},
        {"outside_bars", plantedOutsideBars},
        {"third_track", plantedThirdTrack},
    };
    for (const auto& p : planted) {
        const std::string why = judge(p.fn);
        check(!why.empty(), std::string("planted ") + p.name + " is rejected");
        if (!why.empty()) std::printf("caught planted: %s (%s)\n", p.name, why.c_str());
    }

    if (g_fail) return 1;
    std::printf("register_blend_check: OK\n");
    return 0;
}
