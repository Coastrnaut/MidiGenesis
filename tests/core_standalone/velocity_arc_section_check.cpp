// MG-2116: the velocity arc per section (generate --velocity-arc section). Links only mg_core.
//   (a) humanize with the arc per section: in sections at bars 1, 7 and 15 (6, 8 and 4 bars) each section's softest note is in
//       its first bar, and no later note of the section is as soft;
//   (b) without spans the arc is the four-bar arc of before, note for note;
//   (c) composeSong: "" and "phrase" give the same song, "section" another one with the note "velocity arc: per section";
//   (d) the stored request: "" and "phrase" write no key, "section" is read back, any other value is the arc of before, and a
//       stored request without the key gives the same song again.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

int arcPerSection() {
    const TimeMap tm(480);
    const Tick bar = tm.ticksPerBar(0);
    std::vector<Note> notes;
    for (Tick t = 0; t < 18 * bar; t += 480) {
        Note n;
        n.start = t;
        n.duration = 240;
        n.pitch = 60;
        n.velocity = 100;
        notes.push_back(n);
    }
    gen::HumanizeOptions opt;
    opt.timing = 0;
    opt.velocity = 0;
    opt.gate = 0;
    opt.phraseArc = 1;
    // (b) no spans: the four-bar arc of before
    RandomStream plainRng(3);
    const auto plain = gen::humanize(notes, opt, tm, plainRng);
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const double x = double(notes[i].start % (bar * 4)) / double(bar * 4);
        const int want = static_cast<int>(std::lround(100 * (1.0 + 0.15 * std::sin(3.141592653589793 * x) - 0.05)));
        CHECK(plain[i].velocity == want);
    }
    // (a) spans at bars 1, 7 and 15
    const std::vector<std::pair<int, int>> sections = {{0, 6}, {6, 8}, {14, 4}};
    for (const auto& [start, bars] : sections) opt.sectionSpans.push_back({start * bar, (start + 1) * bar, (start + bars) * bar});
    RandomStream rng(3);
    const auto arced = gen::humanize(notes, opt, tm, rng);
    int sectionsSoftestFirst = 0;
    for (const auto& [start, bars] : sections) {
        int softestFirst = 128, softestLater = 128;
        for (std::size_t i = 0; i < notes.size(); ++i) {
            const Tick t = notes[i].start;
            if (t < start * bar || t >= (start + bars) * bar) continue;
            (t < (start + 1) * bar ? softestFirst : softestLater) = std::min(t < (start + 1) * bar ? softestFirst : softestLater, arced[i].velocity);
        }
        std::printf("section at bar %d: softest in the first bar %d, later %d\n", start + 1, softestFirst, softestLater);
        if (softestFirst < softestLater) ++sectionsSoftestFirst;
    }
    CHECK(sectionsSoftestFirst == 3);
    return 0;
}

std::string songBytes(const gen::ComposeRequest& req, gen::ComposeReport* report = nullptr) {
    auto c = gen::composeSong(req, report);
    if (!c) return "fail: " + c.error().message;
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c.value()));
    return sha256Hex(std::string(bytes.begin(), bytes.end()));
}
gen::ComposeRequest request(const std::string& arc) {
    gen::ComposeRequest r;
    r.preset = "pop";
    r.seed = 7;
    r.form = "a:6,b:8,c:4";
    r.velocityArc = arc;
    return r;
}
bool hasNote(const gen::ComposeReport& rep, const std::string& note) {
    for (const auto& n : rep.notes)
        if (n == note) return true;
    return false;
}

int song() {
    gen::ComposeReport none, phrase, section;
    const std::string a = songBytes(request(""), &none), b = songBytes(request("phrase"), &phrase), c = songBytes(request("section"), &section);
    std::printf("song: %s %s %s\n", a.c_str(), b.c_str(), c.c_str());
    CHECK(a.rfind("fail", 0) != 0 && a == b && a != c);
    CHECK(!hasNote(none, "velocity arc: per section") && !hasNote(phrase, "velocity arc: per section") && hasNote(section, "velocity arc: per section"));
    return 0;
}

int stored() {
    CHECK(!exporter::requestToJson(request("")).contains("velocityArc"));
    CHECK(!exporter::requestToJson(request("phrase")).contains("velocityArc"));
    const Json on = exporter::requestToJson(request("section"));
    CHECK(on["velocityArc"].asString() == "section");
    CHECK(exporter::requestFromJson(on).velocityArc == "section");
    Json odd = on;
    odd["velocityArc"] = "Section";
    CHECK(exporter::requestFromJson(odd).velocityArc.empty());
    // A stored request without the key gives the song of before.
    const auto back = exporter::requestFromJson(exporter::requestToJson(request("")));
    CHECK(back.velocityArc.empty() && songBytes(back) == songBytes(request("")));
    CHECK(songBytes(exporter::requestFromJson(on)) == songBytes(request("section")));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(velocity_arc_section_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (name == "arc") failed = arcPerSection();
    else if (name == "song") failed = song();
    else if (name == "stored") failed = stored();
    else std::fprintf(stderr, "unknown case '%s'\n", name.c_str());
    if (failed == 0) std::printf("velocity_arc_section_check: %s OK\n", name.c_str());
    return failed;
}
