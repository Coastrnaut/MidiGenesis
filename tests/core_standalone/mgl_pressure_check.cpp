// MG-1393 Qt-free check backlog.cap_0103.ac01_express_pressure_mpe_mgl: channel pressure, poly pressure and an MPE part
// written in a plan reach the MIDI file as what they are. The file is read back, so pressure emitted as controller 1
// fails. The expression report counts the events and finds the MPE zone.
#include "files.h"
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/expression_report.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

constexpr Tick kBar = 4 * 480;

std::string padPlan(const std::string& ops) {
    return "MGL 1\nSECTION A 2 BARS\nTRACK PAD { ROLE PAD; CHANNEL 3 }\n"
           "PATCH TRACK PAD BARS 1..2 { NOTE C4 AT BAR 1 LENGTH 2/1; NOTE E4 AT BAR 1 LENGTH 2/1; " + ops + " }\n";
}

// The MPE example of docs/lab/reference/mgl/README.md.
const char* const kMpePlan =
    "MGL 1\nSECTION A 2 BARS\nTRACK ZONE { CHANNEL 1 }\nTRACK VOICE_1 { CHANNEL 2; PROGRAM 89 }\nTRACK VOICE_2 { CHANNEL 3; PROGRAM 89 }\n"
    "PATCH TRACK ZONE BAR 1 { CC 101 = 0 AT BAR 1; CC 100 = 6 AT BAR 1; CC 6 = 2 AT BAR 1 }\n"
    "PATCH TRACK VOICE_1 BARS 1..2 { NOTE C4 AT BAR 1 LENGTH 2/1; PRESSURE 40 AT BAR 1; PRESSURE 90 AT BAR 2; BEND 300 AT BAR 2 }\n"
    "PATCH TRACK VOICE_2 BARS 1..2 { NOTE E4 AT BAR 1 LENGTH 2/1; PRESSURE 20 AT BAR 1; CC 74 = 100 AT BAR 2; BEND -300 AT BAR 2 }\n";

std::optional<Composition> compiled(const mgl::Document& plan) {
    auto r = mgl::compile(plan);
    for (const auto& d : r.diagnostics)
        if (d.severity == mgl::Severity::Error) std::fprintf(stderr, "compile: %s %s\n", d.code.c_str(), d.message.c_str());
    return r.composition;
}
std::optional<Composition> compiled(const std::string& text) {
    auto r = mgl::parseText(text);
    for (const auto& d : r.diagnostics) std::fprintf(stderr, "parse: %s %s\n", d.code.c_str(), d.message.c_str());
    return r.document ? compiled(*r.document) : std::nullopt;
}

bool refused(const std::string& text, const std::string& code) {
    auto parsed = mgl::parseText(text);
    auto diagnostics = parsed.diagnostics;
    if (parsed.document) diagnostics = mgl::compile(*parsed.document).diagnostics;
    const bool found = std::any_of(diagnostics.begin(), diagnostics.end(), [&](const mgl::Diagnostic& d) { return d.code == code; });
    if (!found) std::fprintf(stderr, "not refused with %s: %s\n", code.c_str(), text.c_str());
    return found;
}

// Every channel message of one status kind (0xA0, 0xB0, 0xD0 ...) in the written MIDI file.
struct Message {
    Tick tick;
    int channel;
    std::vector<int> data;
    bool operator==(const Message&) const = default;
};
std::vector<Message> messages(const Composition& song, int kind) {
    std::vector<Message> out;
    const auto file = midi::readSmf(midi::writeSmf(midi::compositionToSmf(song)));
    if (!file.ok()) return out;
    for (const auto& track : file.value().tracks)
        for (const auto& e : track.events)
            if (e.status >= 0x80 && e.status < 0xF0 && (e.status & 0xF0) == kind)
                out.push_back({e.tick, (e.status & 0x0F) + 1, {e.data.begin(), e.data.end()}});
    return out;
}

int checkPressure() {
    const auto song = compiled(padPlan("PRESSURE 80 AT BAR 2; PRESSURE E4 60 AT BAR 2 BEAT 3"));
    CHECK(song);
    CHECK(messages(*song, 0xD0) == (std::vector<Message>{{kBar, 3, {80}}}));
    CHECK(messages(*song, 0xA0) == (std::vector<Message>{{kBar + 960, 3, {64, 60}}}));
    CHECK(messages(*song, 0xB0).empty());  // the planted failure: pressure written as controller 1

    // The same place again: the second event replaces the first, per channel and per key.
    const auto replaced = compiled(padPlan("PRESSURE 10 AT BAR 2; PRESSURE 20 AT BAR 2; PRESSURE C4 30 AT BAR 2; PRESSURE E4 40 AT BAR 2; PRESSURE E4 50 AT BAR 2"));
    CHECK(replaced);
    CHECK(messages(*replaced, 0xD0) == (std::vector<Message>{{kBar, 3, {20}}}));
    CHECK(messages(*replaced, 0xA0) == (std::vector<Message>{{kBar, 3, {60, 30}}, {kBar, 3, {64, 50}}}));

    // Both ends of the range, for the channel and for one key.
    const auto ends = compiled(padPlan("PRESSURE 0 AT BAR 1; PRESSURE 127 AT BAR 2; PRESSURE C4 0 AT BAR 1; PRESSURE C4 127 AT BAR 2"));
    CHECK(ends);
    CHECK(messages(*ends, 0xD0) == (std::vector<Message>{{0, 3, {0}}, {kBar, 3, {127}}}));
    CHECK(messages(*ends, 0xA0) == (std::vector<Message>{{0, 3, {60, 0}}, {kBar, 3, {60, 127}}}));

    CHECK(refused(padPlan("PRESSURE 128 AT BAR 2"), "mgl.sem.range"));
    CHECK(refused(padPlan("PRESSURE E4 128 AT BAR 2"), "mgl.sem.range"));
    CHECK(refused(padPlan("PRESSURE -1 AT BAR 2"), "mgl.sem.range"));
    CHECK(refused(padPlan("PRESSURE E4 -1 AT BAR 2"), "mgl.sem.range"));
    CHECK(refused(padPlan("PRESSURE 80 AT BAR 3"), "mgl.patch.outside_region"));
    CHECK(refused(padPlan("PRESSURE AT BAR 2"), "mgl.parse.bad_pitch") || refused(padPlan("PRESSURE AT BAR 2"), "mgl.parse.expected"));
    return 0;
}

// Text -> plan -> text and JSON -> plan keep every event; PRESSURE is still usable as a name.
int checkForms() {
    const auto plan = mgl::parseText(padPlan("PRESSURE 80 AT BAR 2; PRESSURE E4 60 AT BAR 2 BEAT 3"));
    CHECK(plan.ok());
    const auto text = mgl::formatText(*plan.document);
    CHECK(text.ok() && text.text->find("PRESSURE 80 AT BAR 2") != std::string::npos && text.text->find("PRESSURE E4 60 AT BAR 2 BEAT 3") != std::string::npos);
    const auto again = mgl::parseText(*text.text);
    CHECK(again.ok() && mgl::sameAst(*plan.document, *again.document));
    const auto json = mgl::fromJson(mgl::toJson(*plan.document));
    CHECK(json.ok() && mgl::sameAst(*plan.document, *json.document));
    const auto fromJson = compiled(*json.document);  // the JSON form gives the same messages
    CHECK(fromJson);
    CHECK(messages(*fromJson, 0xD0) == (std::vector<Message>{{kBar, 3, {80}}}));
    CHECK(messages(*fromJson, 0xA0) == (std::vector<Message>{{kBar + 960, 3, {64, 60}}}));
    CHECK(compiled("MGL 1\nSECTION PRESSURE 2 BARS\nTRACK PRESSURE { ROLE PAD }\nPATCH TRACK PRESSURE BAR 1 { NOTE C4 AT BAR 1 LENGTH 1/4 }\n"));
    return 0;
}

// The example of the MGL guide is the one tested here, word for word.
int checkGuide(const char* readme) {
    const std::string guide = mgh::readBytes(readme);
    std::string text;
    for (char ch : guide)
        if (ch != '\r') text += ch;
    CHECK(text.find(kMpePlan) != std::string::npos);
    return 0;
}

int checkMpe() {
    const auto song = compiled(std::string(kMpePlan));
    CHECK(song);
    CHECK(messages(*song, 0xD0) == (std::vector<Message>{{0, 2, {40}}, {kBar, 2, {90}}, {0, 3, {20}}}));
    CHECK(messages(*song, 0xB0) == (std::vector<Message>{{0, 1, {101, 0}}, {0, 1, {100, 6}}, {0, 1, {6, 2}}, {kBar, 3, {74, 100}}}));
    const auto r = analysis::expressionReport(*song);
    CHECK(r.channelPressure == 3 && r.polyPressure == 0 && r.zones.size() == 1);
    const auto& zone = r.zones[0];
    CHECK(zone.channel == 1 && zone.voices == 2 && zone.notes == 2 && zone.bends == 2 && zone.timbre == 1 && zone.pressure == 3);

    const auto pressure = compiled(padPlan("PRESSURE 80 AT BAR 2; PRESSURE E4 60 AT BAR 2 BEAT 3"));
    CHECK(pressure);
    const auto p = analysis::expressionReport(*pressure);
    CHECK(p.channelPressure == 1 && p.polyPressure == 1 && p.zones.empty());
    const auto plain = compiled(padPlan("CC 1 = 80 AT BAR 2; CC 6 = 2 AT BAR 2; BEND 100 AT BAR 2"));
    CHECK(plain && analysis::expressionReport(*plain).empty());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_pressure_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: mgl_pressure_check MGL_GUIDE.md\n");
        return 2;
    }
    if (checkPressure() || checkForms() || checkMpe() || checkGuide(argv[1])) return 1;
    std::printf("mgl_pressure_check: OK\n");
    return 0;
}
