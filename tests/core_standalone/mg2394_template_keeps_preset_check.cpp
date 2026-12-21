// MG-2394 (backlog.r8_121.ac01, extends MG-244): the form-template preview names what the alternative keeps from the
// song, its preset first, and the alternative really keeps it. A planted funk song (D minor, 100 BPM, 4/4, three
// tracks with programs) is previewed against the five arrangement templates of the six MG-244 forms (rondo, theme and
// variations, arch, sonata-allegro, passacaglia for passacaglia and ground bass); also a song without a preset, a
// one-track song and determinism. Planted failure: with MG-244/MG-442 behaviour the kept line is absent. Qt-free
// (mg_core only), offline. Prints "mg2394_template_keeps_preset_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/arrange/templates.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick B = 1920;

Composition song(int tracks, bool preset) {
    Composition c;
    c.title = "kept fixture";
    c.key = {2, "minor"};
    c.timeMap.setTempoMicros(0, 600000);  // 100 BPM
    if (preset) c.metadata["preset"] = "funk";
    Section verse;
    verse.label = "verse";
    verse.type = "verse";
    verse.startBar = 0;
    verse.bars = 4;
    Section chorus = verse;
    chorus.label = "chorus";
    chorus.type = "chorus";
    chorus.startBar = 4;
    c.sections = {verse, chorus};
    const TrackRole roles[] = {TrackRole::Bass, TrackRole::Lead, TrackRole::Pad};
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "t" + std::to_string(t);
        tr.role = roles[t];
        tr.channel = t;
        tr.controls.push_back({0, ControlType::ProgramChange, 30 + t, 0});
        for (int bar = 0; bar < 8; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B;
            n.duration = 480;
            n.pitch = 40 + 12 * t + bar;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

int programOf(const Track& t) {
    for (const auto& e : t.controls)
        if (e.tick == 0 && e.type == ControlType::ProgramChange) return e.a;
    return -1;
}

std::string secondLine(const std::string& text) {
    const auto a = text.find('\n');
    if (a == std::string::npos) return {};
    const auto b = text.find('\n', a + 1);
    return text.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
}

}  // namespace

MG_TEST_MAIN(mg2394_template_keeps_preset_check) {
    const Composition funk = song(3, true);
    const char* forms[] = {"classical_rondo", "classical_theme_variations", "exp_arch_palindrome", "classical_sonata_allegro",
                           "classical_passacaglia"};
    for (const char* id : forms) {
        auto a = adaptToTemplate(funk, id);
        CHECK(a.ok());
        const std::string line = secondLine(a->text());
        CHECK(line == "Kept from the song: preset funk, key D minor, tempo 100 BPM, metre 4/4, instruments of 3 tracks");
        CHECK(a->kept.preset == "funk" && a->kept.key == "D minor" && a->kept.tempoBpm == 100 && a->kept.tracks == 3);
        CHECK(a->kept.meterNumerator == 4 && a->kept.meterDenominator == 4);
        // The alternative keeps what the line says.
        const Composition& r = a->result;
        CHECK(r.metadata.count("preset") && r.metadata.at("preset") == "funk");
        CHECK(r.key == funk.key && r.timeMap.microsAt(0) == 600000u);
        CHECK(r.timeMap.meterAtBar(0).numerator == 4 && r.timeMap.meterAtBar(0).denominator == 4);
        CHECK(r.tracks.size() == 3);
        for (std::size_t t = 0; t < 3; ++t) CHECK(programOf(r.tracks[t]) == programOf(funk.tracks[t]));
        CHECK(adaptToTemplate(funk, id)->text() == a->text());  // deterministic
    }
    // A template in another metre: the song's metre is kept and the metre notice stays.
    {
        auto a = adaptToTemplate(funk, "classical_rondo");  // written in 2/4
        CHECK(a->text().find("is kept and template bars count as song bars") != std::string::npos);
    }
    // No preset; one track.
    {
        auto a = adaptToTemplate(song(1, false), "classical_rondo");
        CHECK(a.ok());
        CHECK(secondLine(a->text()) == "Kept from the song: preset none, key D minor, tempo 100 BPM, metre 4/4, instruments of 1 track");
        CHECK(a->result.metadata.count("preset") == 0);
    }
    std::printf("mg2394_template_keeps_preset_check: OK\n");
    return 0;
}
