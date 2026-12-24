// MG-3023: the section energy preview lists, per section, the parts entering and leaving and the controller motions,
// beside the energy curve's target and measured energy. Modes: layers (the planted four-section song and the edge
// cases) and planted (a preview with the motions or the exits removed must be rejected). The song is made up.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/arrange/energy_curve.h"
#include "midigenesis/arrange/energy_preview.h"
#include "midigenesis/core/project.h"

#define EP_CHECK(x) do { if (!(x)) { std::printf("energy_preview_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick kBar = 1920;

Track part(const std::string& name, TrackRole role, int fromBar, int toBar) {
    Track t;
    t.name = name;
    t.role = role;
    for (int b = fromBar; b < toBar; ++b) {
        Note n;
        n.start = b * kBar;
        n.duration = kBar / 2;
        n.pitch = role == TrackRole::Drums ? 36 : 60;
        t.notes.push_back(n);
    }
    return t;
}

// Intro (drums), verse (+bass), chorus (+pad, the pad's volume 70 -> 110), outro (-bass, -pad); 4 bars each.
Composition planted() {
    Composition c;
    const char* labels[] = {"intro", "verse", "chorus", "outro"};
    const double targets[] = {0.2, 0.5, 0.8, 0.3};
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = labels[i];
        s.startBar = i * 4;
        s.bars = 4;
        s.energy = targets[i];
        c.sections.push_back(s);
    }
    c.tracks.push_back(part("Drums", TrackRole::Drums, 0, 16));
    c.tracks.push_back(part("Bass", TrackRole::Bass, 4, 12));
    auto pad = part("Pad 1", TrackRole::Pad, 8, 12);
    for (int i = 0; i < 5; ++i) pad.controls.push_back({8 * kBar + i * kBar / 2, ControlType::ControlChange, 7, 70 + i * 10});
    pad.controls.push_back({8 * kBar, ControlType::ControlChange, 10, 64});  // a held controller: one value, no motion
    pad.controls.push_back({8 * kBar, ControlType::ControlChange, 10, 64});
    c.tracks.push_back(pad);
    return c;
}

// The comparison used by both modes: the rows against the planted expectation.
bool matchesPlanted(const std::vector<SectionPreviewRow>& rows) {
    if (rows.size() != 4) return false;
    const std::vector<std::vector<std::string>> in = {{"Drums (drums)"}, {"Bass (bass)"}, {"Pad 1 (pad)"}, {}};
    const std::vector<std::vector<std::string>> out = {{}, {}, {}, {"Bass (bass)", "Pad 1 (pad)"}};
    for (std::size_t i = 0; i < 4; ++i)
        if (rows[i].entering != in[i] || rows[i].leaving != out[i]) return false;
    if (!rows[0].motions.empty() || !rows[1].motions.empty() || !rows[3].motions.empty() || rows[2].motions.size() != 1) return false;
    const auto& m = rows[2].motions[0];
    return m.part == "Pad 1" && m.name == "volume" && m.number == 7 && m.first == 70 && m.last == 110 && m.lowest == 70 && m.highest == 110 && m.direction == "up";
}

int layers() {
    const auto song = planted();
    const std::string curveBefore = buildEnergyCurve(song).value().text();
    const std::string songBefore = toJson(song).dump();
    const auto rows = sectionEnergyPreview(song);
    EP_CHECK(rows.ok() && matchesPlanted(rows.value()));
    // Targets and measured energy come from the curve.
    const auto curve = buildEnergyCurve(song).value();
    for (const auto& r : rows.value()) {
        EP_CHECK(r.target == curve.sections[r.index].target);
        EP_CHECK(r.measured == curve.sections[r.index].measuredMean);
    }
    const std::string text = sectionEnergyPreviewText(rows.value());
    EP_CHECK(text.find("chorus (bar 9, 4 bars): target 0.80, measured ") != std::string::npos);
    EP_CHECK(text.find("  motion: Pad 1 volume up 70 -> 110 (70..110)") != std::string::npos);
    EP_CHECK(text.find("intro (bar 1, 4 bars)") != std::string::npos && text.find("  out: no change") != std::string::npos);
    // Read-only: the curve text and the song are unchanged.
    EP_CHECK(buildEnergyCurve(song).value().text() == curveBefore && toJson(song).dump() == songBefore);
    // A boundary event belongs to the section that starts there; a falling bend is down; a program change is listed apart.
    auto edge = planted();
    edge.tracks[1].controls.push_back({12 * kBar, ControlType::PitchBend, 0, 2000});
    edge.tracks[1].controls.push_back({12 * kBar + 100, ControlType::PitchBend, 0, -2000});
    edge.tracks[0].controls.push_back({4 * kBar, ControlType::ProgramChange, 5, 0});
    const auto e = sectionEnergyPreview(edge).value();
    EP_CHECK(e[3].motions.size() == 1 && e[3].motions[0].kind == "pitch_bend" && e[3].motions[0].direction == "down" && e[3].motions[0].lowest == -2000);
    EP_CHECK(e[1].programChanges.size() == 1 && e[1].programChanges[0] == "Drums program 0 -> 5" && e[1].motions.empty());
    // Up then down is both.
    auto wave = planted();
    wave.tracks[2].controls.push_back({11 * kBar, ControlType::ControlChange, 7, 90});
    EP_CHECK(sectionEnergyPreview(wave).value()[2].motions[0].direction == "both");
    // No declared sections.
    Composition none = planted();
    none.sections.clear();
    EP_CHECK(sectionEnergyPreview(none).value().empty() && sectionEnergyPreviewText({}) == "no declared sections\n");
    // 200 bars x 16 tracks under 100 ms.
    Composition big;
    for (int i = 0; i < 25; ++i) {
        Section s;
        s.label = "s" + std::to_string(i);
        s.startBar = i * 8;
        s.bars = 8;
        big.sections.push_back(s);
    }
    for (int t = 0; t < 16; ++t) {
        auto tr = part("T" + std::to_string(t), TrackRole::Piano, (t * 8) % 200, 200);
        for (int b = 0; b < 200; ++b) tr.controls.push_back({b * kBar, ControlType::ControlChange, 11, (b * 7) % 128});
        big.tracks.push_back(tr);
    }
    // SC-003: the preview's own work beside the curve the panel already holds (the MG-441 curve is timed apart).
    const auto t1 = std::chrono::steady_clock::now();
    const auto bigCurve = buildEnergyCurve(big);
    const auto curveMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
    EP_CHECK(bigCurve.ok());
    const auto t0 = std::chrono::steady_clock::now();
    const auto bigRows = sectionEnergyPreview(big, bigCurve.value());
    const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    EP_CHECK(bigRows.size() == 25);
    EP_CHECK(sectionEnergyPreviewText(bigRows) == sectionEnergyPreviewText(sectionEnergyPreview(big).value()));
    std::printf("energy_preview_check: 200 bars x 16 tracks: preview %.1f ms beside the energy curve's %.1f ms\n", ms, curveMs);
    EP_CHECK(ms < 100.0);
    return 0;
}

int plantedMode() {
    const auto rows = sectionEnergyPreview(planted()).value();
    EP_CHECK(matchesPlanted(rows));
    int rejected = 0;
    auto noMotion = rows;  // the chorus motion dropped
    noMotion[2].motions.clear();
    rejected += matchesPlanted(noMotion) ? 0 : 1;
    auto noExits = rows;  // the outro exits dropped
    noExits[3].leaving.clear();
    rejected += matchesPlanted(noExits) ? 0 : 1;
    EP_CHECK(rejected == 2);
    std::printf("energy_preview_check: OK planted (2 faults rejected)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(energy_preview_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "layers") {
        if (layers() != 0) return 1;
        std::printf("energy_preview_check: OK layers\n");
        return 0;
    }
    if (mode == "planted") return plantedMode();
    std::printf("energy_preview_check: unknown mode '%s'\n", mode.c_str());
    return 2;
}
