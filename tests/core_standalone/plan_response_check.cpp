// MG-3331 backlog.mg3331.<case>: one control of a plan at two values and one seed; each part's result and, apart from it, its
// causes (specs/3331-mg-3331-full-review-group-draft-05a/spec.md, AC table). The songs come from the product's own compile
// (orch::wb::loadPlan), or from a planted loader where exact notes are counted. Usage: plan_response_check <case>; prints
// "plan_response_check: OK <case>".
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <map>
#include <string>

#include "midigenesis/mgl/plan_response.h"
#include "midigenesis/orchestration/workbench.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::mgl;
using rewrite::PlanParam;

const std::string kHead = "MGL 1\nKEY D_MINOR\nTEMPO 120\n"
                          "SECTION VERSE 4 BARS { ENERGY 0.3 }\nSECTION CHORUS 4 BARS { ENERGY 0.6 }\nHARMONY { i | VI | III | VII }\n";
const std::string kPlan = kHead +
                          "TRACK DRUMS { ENGINE drums_rock; ROLE drums; IN CHORUS { PARAM energy = 0.5 } }\n"
                          "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"
                          "TRACK PAD { ENGINE pad_voice_led; ROLE pad }\n"
                          "TRACK LEAD { ENGINE contour_arch; ROLE lead; PARAM density = 2 }\n";

Result<ResponseSong> real(const std::string& text, std::uint64_t seed) {
    auto r = orch::wb::loadPlan(text, seed);
    if (!r.ok()) return orch::wb::planPathRefusal(r);
    return ResponseSong{std::move(*r.composition), std::move(r.engineSwaps)};
}

ResponseInput ask(PlanParam p, double from, double to, const std::string& text = kPlan) {
    ResponseInput in;
    in.text = text;
    in.param = p;
    in.from = from;
    in.to = to;
    in.seed = 7;
    return in;
}
Result<ResponseReport> run(const ResponseInput& in, const LoadFn& load = real, const EngineParamFn& param = registeredEngineParam) { return controlResponse(in, load, param); }

const TrackResponse& part(const ResponseReport& r, const std::string& name) {
    static const TrackResponse kNone;
    for (const auto& t : r.tracks)
        if (t.name == name) return t;
    std::fprintf(stderr, "no part %s\n", name.c_str());
    return kNone;
}
const ResponseCause* cause(const TrackResponse& t, const std::string& name) {
    for (const auto& c : t.causes)
        if (c.cause == name) return &c;
    return nullptr;
}

// A song of one part PAD with these notes {start, length, pitch, velocity}, for the plan's 8 bars of 4/4.
struct N {
    Tick start, length;
    int pitch, velocity;
};
Composition pad(const std::vector<N>& notes) {
    Composition c;
    c.sections = {{"VERSE", "", 0, 4}, {"CHORUS", "", 4, 4}};
    Track t;
    t.name = "PAD";
    t.engine = "pad_voice_led";
    for (const auto& n : notes) {
        Note x;
        x.start = n.start;
        x.duration = n.length;
        x.pitch = n.pitch;
        x.velocity = n.velocity;
        t.notes.push_back(x);
    }
    c.tracks.push_back(t);
    return c;
}
// A loader that gives `a` for the first plan and `b` for the second.
LoadFn planted(Composition a, Composition b) {
    return [a, b, calls = 0](const std::string&, std::uint64_t) mutable -> Result<ResponseSong> { return ResponseSong{calls++ ? b : a, {}}; };
}
const std::string kPadPlan = kHead + "TRACK PAD { ENGINE pad_voice_led; ROLE pad }\n";
constexpr Tick kBar = 1920;

int ac01_inactive() {  // CX002-0003; swing is set only on the test part
    auto in = ask(PlanParam::Swing, 0, 1);
    in.probe = true;
    const auto r = run(in);
    CHECK(r.ok() && !r.value().refusal);
    const auto& p = part(r.value(), "PAD");
    CHECK(p.result == "same" && p.causes.size() == 1 && p.causes[0].cause == "inactive" && p.causes[0].engine == "pad_voice_led");
    CHECK((p.causes[0].sections == std::vector<std::string>{"VERSE", "CHORUS"}));
    CHECK(p.bars.empty() && !p.inside.any() && !p.outside.any());  // not a small change of 0
    CHECK(part(r.value(), "E03_SWING").result == "changed");
    CHECK(r.value().arrangementSame);
    // This engine has a swing, but the plan does not set it on the part.
    in.text = kHead + "TRACK LEAD { ENGINE groove_swing_riff; ROLE lead }\n";
    const auto own = run(in);
    CHECK(own.ok() && part(own.value(), "LEAD").result == "same" && part(own.value(), "LEAD").causes.size() == 1 && cause(part(own.value(), "LEAD"), "not_set"));
    return 0;
}

int ac02_notes_per_bar() {  // CX007-0232, and research 2026-12-25: four counts, the paired mean, notes per quarter note
    const auto a = pad({{0, 480, 60, 80}, {480, 480, 62, 80}, {960, 480, 64, 80}, {1440, 480, 65, 80}, {kBar, 480, 60, 90}});
    const auto b = pad({{0, 240, 60, 90}, {480, 480, 62, 100}, {960, 480, 64, 80}, {1440, 480, 67, 80}, {1440, 480, 69, 20}});
    const auto r = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b));
    CHECK(r.ok());
    const auto& p = part(r.value(), "PAD");
    CHECK(p.result == "changed" && p.bars.size() == 8);
    const auto& one = p.bars[0];
    CHECK(one.changes.added == 2 && one.changes.removed == 1 && one.changes.lengthChanged == 1 && one.changes.velocityChanged == 2);
    CHECK(one.pairedVelocityChange && *one.pairedVelocityChange == 10.0);  // (10 + 20 + 0) / 3: the added note of velocity 20 has no part in it
    CHECK(one.notesPerQuarterA == 1.0 && one.notesPerQuarterB == 1.25);
    CHECK(one.velocityA == 80.0 && one.velocityB == 74.0);
    const auto& two = p.bars[1];
    CHECK(two.changes.removed == 1 && !two.pairedVelocityChange && two.velocityA == 90.0 && !two.velocityB && !two.noNotes);
    CHECK(p.bars[2].noNotes && !p.bars[2].pairedVelocityChange && !p.bars[2].changes.any());
    const Json j = toJson(r.value())["tracks"].asArray()[0]["bars"].asArray()[1];
    CHECK(j["paired_velocity_change"].isNull() && j["velocity_b"].isNull() && j["notes_per_quarter_b"].asDouble() == 0.0);
    return 0;
}

int per_quarter_in_other_metre() {  // the unit is the quarter note, not the beat of the metre
    auto a = pad({{0, 240, 60, 80}, {240, 240, 62, 80}, {480, 240, 64, 80}});
    a.timeMap.setMeter(0, 6, 8);
    auto b = a;
    b.tracks[0].notes[0].velocity = 81;
    const auto r = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b));
    CHECK(r.ok() && part(r.value(), "PAD").bars[0].notesPerQuarterA == 1.0);  // 3 notes in 3 quarter notes
    return 0;
}

int doubled_note() {  // one of two equal notes is louder: one change, not two
    const auto a = pad({{0, 480, 60, 80}, {0, 480, 60, 90}});
    const auto b = pad({{0, 480, 60, 90}, {0, 480, 60, 95}});
    const auto r = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b));
    CHECK(r.ok());
    const auto& c = part(r.value(), "PAD").bars[0].changes;
    CHECK(c.velocityChanged == 1 && c.added == 0 && c.removed == 0);
    return 0;
}

int ac03_notes_vs_velocity() {  // CX007-0238: the pad has no `energy`; the section's energy makes it louder and adds no note
    const auto r = run(ask(PlanParam::Energy, 0.1, 0.4));
    CHECK(r.ok() && !r.value().refusal);
    const auto& p = part(r.value(), "PAD");
    CHECK(p.result == "changed" && p.inside.added == 0 && p.inside.removed == 0 && p.inside.lengthChanged == 0 && p.inside.velocityChanged > 0);
    CHECK(p.bars[0].pairedVelocityChange && *p.bars[0].pairedVelocityChange > 0);
    CHECK(!cause(p, "inactive"));  // a cause is never given instead of a change
    return 0;
}

int ac04_fields_apart() {  // CX012-0008: articulation and controllers have fields of their own
    const auto a = pad({{0, 480, 60, 80}});
    auto b = a;
    b.tracks[0].notes[0].articulation = Articulation::Staccato;
    auto r = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b));
    CHECK(r.ok());
    const auto& c = part(r.value(), "PAD").bars[0].changes;
    CHECK(c.articulationChanged == 1 && c.velocityChanged == 0 && c.lengthChanged == 0 && c.added == 0);
    b = a;
    b.tracks[0].controls.push_back({0, ControlType::ControlChange, 11, 90});
    r = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b));
    CHECK(r.ok() && part(r.value(), "PAD").result == "changed" && part(r.value(), "PAD").controllersChanged && !part(r.value(), "PAD").inside.any());
    b = a;
    b.tracks[0].notes[0].velocity = 127;
    r = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b));
    CHECK(r.ok() && part(r.value(), "PAD").bars[0].atLimitA == 0 && part(r.value(), "PAD").bars[0].atLimitB == 1);
    return 0;
}

int ac05_refused() {  // CX012-0064, and the usage refusals: nothing is made
    int made = 0;
    const LoadFn count = [&](const std::string& t, std::uint64_t s) { ++made; return real(t, s); };
    const auto code = [&](const ResponseInput& in) {
        const auto r = run(in, count);
        return r.ok() ? std::string("ok") : r.error().code;
    };
    const auto high = run(ask(PlanParam::Density, 0.5, 1.4), count);
    CHECK(!high.ok() && high.error().code == "mgl.response.value" && high.error().message.find("1.4") != std::string::npos &&
          high.error().message.find("0 to 1") != std::string::npos);
    CHECK(code(ask(PlanParam::Velocity, 1, 2.5)) == "mgl.response.value");
    CHECK(code(ask(PlanParam::Energy, 0.5, 0.5)) == "mgl.response.same_value");
    auto in = ask(PlanParam::Energy, 0, 1);
    in.section = "BRIDGE";
    CHECK(code(in) == "mgl.response.section");
    in = ask(PlanParam::Density, 0, 1);
    in.section = "CHORUS";  // DENSITY belongs to a part, so the section would be ignored
    CHECK(code(in) == "mgl.response.section");
    CHECK(code(ask(PlanParam::Swing, 0, 1)) == "mgl.response.no_line");  // no line of the plan holds a swing
    CHECK(code(ask(PlanParam::Velocity, 0.5, 1, kPadPlan)) == "mgl.response.no_line");  // no drum part
    CHECK(made == 0);
    return 0;
}

int ac06_effective() {  // CX014-0179
    const auto r = run(ask(PlanParam::Energy, 0, 1));
    CHECK(r.ok());
    const auto& e = part(r.value(), "DRUMS").effective;
    CHECK(e.size() == 2 && e[0].section == "VERSE" && e[0].a == 0.0 && e[0].b == 1.0 && e[0].step.empty());
    CHECK(e[1].section == "CHORUS" && e[1].a == 0.5 && e[1].b == 0.5 && e[1].step == "override");
    // An engine that takes the control as a whole number: both values become 0. No shipped engine does, so it is planted here.
    const EngineParamFn whole = [](const std::string&, const std::string& name) {
        return std::optional<gen::ParamSpec>(gen::ParamSpec{name, 0.0, 4.0, 1.0, "", false, false, true});
    };
    const auto song = pad({{0, 480, 60, 80}});
    const auto same = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(song, song), whole);
    CHECK(same.ok());
    const auto& p = part(same.value(), "PAD");
    const auto* c = cause(p, "rounded");
    CHECK(p.result == "same" && p.causes.size() == 1 && c && c->value == 0.0 && p.effective[0].step == "truncated");
    // The same engine, and values that stay apart: the engine read them and plays the same.
    const auto apart = run(ask(PlanParam::Energy, 0, 1, kPadPlan), planted(song, song), whole);
    CHECK(apart.ok() && part(apart.value(), "PAD").causes.size() == 1 && cause(part(apart.value(), "PAD"), "unchanged_at_seed"));
    return 0;
}

int ac07_per_instrument() {  // CX014-0208
    const auto r = run(ask(PlanParam::Energy, 0.1, 0.4));
    CHECK(r.ok() && r.value().tracks.size() == 4);
    for (const auto& t : r.value().tracks) CHECK(!t.name.empty() && !t.role.empty() && !t.engine.empty() && t.present == "both");
    CHECK(part(r.value(), "BASS").engine == "bass_root_fifth" && part(r.value(), "BASS").role == "bass");
    return 0;
}

int ac08_one_control() {  // CX015-0023 and CX017-0039
    const auto r = run(ask(PlanParam::Energy, 0.1, 0.4));
    CHECK(r.ok() && r.value().lines.size() == 2 && r.value().onlyThisControl && r.value().arrangementSame);
    CHECK(r.value().lines[0].a == "SECTION VERSE 4 BARS { ENERGY 0.1 }" && r.value().lines[0].b == "SECTION VERSE 4 BARS { ENERGY 0.4 }");
    // A song with another arrangement is named.
    auto a = pad({{0, 480, 60, 80}}), b = a;
    b.sections[1].bars = 5;
    CHECK(!run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b)).value().arrangementSame);
    return 0;
}

int ac10_section() {  // CX016-0056: a change outside the section is listed, never hidden
    auto in = ask(PlanParam::Energy, 0.1, 0.9);
    in.section = "CHORUS";
    const auto r = run(in);
    CHECK(r.ok() && r.value().lines.size() == 1 && r.value().lines[0].b.find("CHORUS") != std::string::npos);
    const auto& p = part(r.value(), "PAD");
    CHECK(p.inside.velocityChanged > 0 && !p.outside.any() && !p.bars[3].inSection && p.bars[4].inSection && p.effective.size() == 1);
    in = ask(PlanParam::Energy, 0.1, 0.9, kPadPlan);
    in.section = "CHORUS";
    const auto leak = run(in, planted(pad({{0, 480, 60, 80}, {4 * kBar, 480, 60, 80}}), pad({{0, 480, 60, 70}, {4 * kBar, 480, 60, 90}})));
    CHECK(leak.ok() && part(leak.value(), "PAD").inside.velocityChanged == 1 && part(leak.value(), "PAD").outside.velocityChanged == 1);
    return 0;
}

int ac11_overridden() {  // CX016-0105, and research 2026-12-25: overridden may stand beside changed
    const auto r = run(ask(PlanParam::Energy, 0, 1));
    CHECK(r.ok());
    const auto& d = part(r.value(), "DRUMS");
    const auto* c = cause(d, "overridden");
    CHECK(c && c->value == 0.5 && c->source == "in_block" && c->sections == std::vector<std::string>{"CHORUS"});
    CHECK(d.result == "changed" && !cause(d, "inactive"));  // the section's energy still moves the loudness of the chorus
    bool chorusLouder = false;
    for (const auto& b : d.bars)
        if (b.bar > 4) {
            CHECK(b.changes.added == 0 && b.changes.removed == 0);  // the pattern of the chorus is held by the override
            chorusLouder = chorusLouder || b.changes.velocityChanged > 0;
        }
    CHECK(chorusLouder);
    CHECK(part(r.value(), "PAD").causes.empty());
    // Alone: a part that plays only where its own DENSITY holds. The control writes the first line, the IN line stays.
    const auto held = run(ask(PlanParam::Density, 0.2, 0.9, kHead + "TRACK LEAD { ENGINE contour_arch; ROLE lead; SECTIONS CHORUS;\n  IN CHORUS { DENSITY 0.5 } }\n"));
    CHECK(held.ok() && !held.value().refusal);
    const auto& lead = part(held.value(), "LEAD");
    CHECK(lead.result == "same" && lead.causes.size() == 1 && lead.causes[0].cause == "overridden" && lead.causes[0].value == 0.5 && lead.causes[0].source == "in_block");
    return 0;
}

int density_is_not_the_parameter() {  // research 2026-12-25: DENSITY 0..1 is not the engine's `density`, 1 to 4 notes per beat
    const auto r = run(ask(PlanParam::Density, 0.3, 0.9));
    CHECK(r.ok() && !r.value().refusal);
    const auto& lead = part(r.value(), "LEAD");  // it also writes PARAM density = 2
    CHECK(lead.result == "changed" && lead.causes.empty());
    CHECK(lead.effective[0].a == 0.3 && lead.effective[0].b == 0.9 && lead.effective[0].step.empty());
    CHECK(lead.inside.added > lead.inside.removed);
    return 0;
}

int added_removed() {  // a part that only one of the two songs has
    const auto a = pad({{0, 480, 60, 80}});
    auto b = a;
    b.tracks.push_back(a.tracks[0]);
    b.tracks[1].name = "EXTRA";
    const auto r = run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(a, b));
    CHECK(r.ok() && part(r.value(), "PAD").result == "same" && !r.value().arrangementSame);
    CHECK(part(r.value(), "EXTRA").present == "only_b" && part(r.value(), "EXTRA").result == "changed" && part(r.value(), "EXTRA").inside.added == 1);
    CHECK(part(run(ask(PlanParam::Energy, 0.1, 0.4, kPadPlan), planted(b, a)).value(), "EXTRA").present == "only_a");
    return 0;
}

int unavailable() {  // the drum engine takes velocity up to 1.5, so the plan with 2 gives no song
    const auto r = run(ask(PlanParam::Velocity, 1, 2));
    CHECK(r.ok() && r.value().refusal && r.value().failedValue == 2.0 && r.value().tracks.empty());
    const Json j = toJson(r.value());
    CHECK(j["status"].asString() == "unavailable" && !j["refusal"]["code"].asString().empty());
    CHECK(j["text"].asString().find("Not available") != std::string::npos);
    return 0;
}

int repeat() {
    const auto in = ask(PlanParam::Energy, 0.1, 0.4);
    CHECK(toJson(run(in).value()).dump() == toJson(run(in).value()).dump());
    return 0;
}

const std::map<std::string, std::function<int()>> kCases{
    {"ac01_inactive", ac01_inactive}, {"ac02_notes_per_bar", ac02_notes_per_bar}, {"ac03_notes_vs_velocity", ac03_notes_vs_velocity},
    {"ac04_fields_apart", ac04_fields_apart}, {"ac05_refused", ac05_refused}, {"ac06_effective", ac06_effective},
    {"ac07_per_instrument", ac07_per_instrument}, {"ac08_one_control", ac08_one_control}, {"ac10_section", ac10_section},
    {"ac11_overridden", ac11_overridden}, {"added_removed", added_removed}, {"density_is_not_the_parameter", density_is_not_the_parameter},
    {"doubled_note", doubled_note}, {"per_quarter_in_other_metre", per_quarter_in_other_metre}, {"repeat", repeat}, {"unavailable", unavailable}};
}  // namespace

MG_TEST_MAIN_ARGS(plan_response_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    const auto it = kCases.find(name);
    if (it == kCases.end()) {
        std::fprintf(stderr, "unknown case '%s'\n", name.c_str());
        return 2;
    }
    if (const int rc = it->second()) return rc;
    std::printf("plan_response_check: OK %s\n", name.c_str());
    return 0;
}
