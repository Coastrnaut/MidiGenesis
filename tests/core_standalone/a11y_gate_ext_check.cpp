// Qt-free MG-2787 check (specs/2787-mg-2787-extends-mg-541-accessibility-gate).
// ac01: every text the piano roll canvas draws (labels of active, context, locked and selected notes on 14 tracks with
//       a custom colour) is measured against the colour under it in light, dark and high contrast; all >= 4.5:1; a
//       planted low-contrast text is reported with its ratio. ac01-planted: the passed MG-541 state measures widget
//       colours only (no canvas rows), so the planted text is missed; the same oracle must catch that.
// rules: readingOrderUpMoves and the five accessibility-tree rules on planted cases (each reported once, a clean tree
//       none).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/canvas_contrast.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/shell/a11y_rules.h"

using namespace mg;
using namespace mg::roll;

namespace {

int fail(const std::string& what) {
    std::fprintf(stderr, "a11y_gate_ext_check: FAIL %s\n", what.c_str());
    return 1;
}

struct Canvas {
    Composition song;
    std::vector<DrawList> lists;  // light, dark, high contrast
    std::vector<StableId> selected;
};

Canvas canvas() {
    Canvas cv;
    Composition& c = cv.song;
    for (int i = 0; i < 14; ++i) {
        Track t;
        t.id = c.allocateId();
        for (int k = 0; k < 3; ++k) {
            Note n;
            n.id = c.allocateId();
            n.start = k * 1920;
            n.duration = 1920;
            n.pitch = 40 + i * 3;
            n.locked = (i == 1);
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    auto scene = Scene::build(c).value();
    auto layers = TrackLayerModel::fromSong(c).value();
    (void)layers.setColor(c.tracks[2].id, std::string("#0055BB"));
    (void)layers.setActive(c.tracks[3].id);
    cv.selected = {c.tracks[3].notes[1].id};
    Viewport vp;
    vp.width = 1200;
    vp.height = 1000;
    vp.scrollY = (127 - 82) * 8 - 10;
    const TrackPalette& p = TrackPalette::builtin();
    for (Theme t : {Theme::Light, Theme::Dark, Theme::HighContrast})
        cv.lists.push_back(buildDrawList(scene, layers.renderOrder(), vp, makeRenderTheme(p, t, &layers), nullptr, cv.selected));
    return cv;
}

// A copy of a draw list with one planted text whose ink is close to the note colour under it.
DrawList withPlantedText(DrawList dl) {
    for (const DrawBatch& b : dl.batches) {
        if (b.kind != CmdKind::Rects || b.layer != DrawLayer::Active || b.rects.empty()) continue;
        const RectCmd r = b.rects.front();
        const Rgba fill = dl.styles[b.style].fill;
        DrawBatch t;
        t.layer = DrawLayer::Label;
        t.kind = CmdKind::Texts;
        dl.styles.push_back({{std::uint8_t(fill.r ^ 8), fill.g, fill.b, 255}, fill, FillPattern::Solid, Outline::None});
        t.style = std::uint32_t(dl.styles.size() - 1);
        t.texts.push_back({r.x + 1, r.y, "planted"});
        dl.batches.push_back(t);
        return dl;
    }
    return dl;
}

std::size_t textCount(const DrawList& dl) {
    std::size_t n = 0;
    for (const DrawBatch& b : dl.batches) n += b.texts.size();
    return n;
}

// The oracle over a measurement: every drawn text has a row, the planted one is below 4.5 and every other row passes.
std::string oracle(const DrawList& planted, const std::vector<CanvasTextRow>& rows) {
    if (rows.size() != textCount(planted))
        return std::to_string(rows.size()) + " of " + std::to_string(textCount(planted)) + " drawn texts measured";
    bool plantedCaught = false;
    for (const CanvasTextRow& r : rows) {
        if (r.text == "planted") plantedCaught = r.ratio < kCanvasTextMinContrast;
        else if (r.ratio < kCanvasTextMinContrast)
            return "text '" + r.text + "' at " + std::to_string(r.x) + "," + std::to_string(r.y) + " is " +
                   std::to_string(r.ratio) + ":1";
    }
    return plantedCaught ? std::string{} : std::string("the planted low-contrast text was not reported");
}

int ac01() {
    const Canvas cv = canvas();
    const char* themes[] = {"light", "dark", "high-contrast"};
    std::size_t measured = 0;
    double lowest = 100;
    for (std::size_t i = 0; i < cv.lists.size(); ++i) {
        const auto rows = canvasTextContrast(cv.lists[i]);
        if (rows.size() != textCount(cv.lists[i]) || rows.empty())
            return fail(std::string(themes[i]) + ": " + std::to_string(rows.size()) + " rows for " +
                        std::to_string(textCount(cv.lists[i])) + " texts");
        for (const CanvasTextRow& r : rows) {
            if (r.ratio < kCanvasTextMinContrast)
                return fail(std::string(themes[i]) + ": '" + r.text + "' is " + std::to_string(r.ratio) + ":1 over " + toHex(r.under));
            lowest = std::min(lowest, r.ratio);
        }
        measured += rows.size();
        const DrawList planted = withPlantedText(cv.lists[i]);
        if (const std::string f = oracle(planted, canvasTextContrast(planted)); !f.empty()) return fail(std::string(themes[i]) + ": " + f);
    }
    // Translucent layers are composited: a half-transparent black rect over white reads as mid grey.
    DrawList t;
    t.styles = {{{255, 255, 255, 255}, {}, FillPattern::Solid, Outline::None},
                {{0, 0, 0, 128}, {}, FillPattern::Solid, Outline::None},
                {{0, 0, 0, 255}, {}, FillPattern::Solid, Outline::None}};
    DrawBatch bg{DrawLayer::Background, CmdKind::Rects, 0, {{0, 0, 100, 100, 0}}, {}, {}};
    DrawBatch ghost{DrawLayer::Ghost, CmdKind::Rects, 1, {{0, 0, 50, 50, 1}}, {}, {}};
    DrawBatch txt{DrawLayer::Label, CmdKind::Texts, 2, {}, {}, {{10, 10, "on ghost"}, {60, 60, "on canvas"}}};
    t.batches = {bg, ghost, txt};
    const auto rows = canvasTextContrast(t);
    if (rows.size() != 2 || rows[0].under.r < 120 || rows[0].under.r > 135 || rows[1].under != Rgba{255, 255, 255, 255})
        return fail("translucent compositing or the canvas fallback is wrong");
    std::printf("a11y_gate_ext_check: OK ac01 (%zu canvas texts measured in 3 themes, lowest %.2f:1; planted caught)\n", measured, lowest);
    return 0;
}

// The passed MG-541 state: contrast measured on widget palettes only; the canvas yields no rows.
std::vector<CanvasTextRow> passedState(const DrawList&) { return {}; }

int ac01Planted() {
    const Canvas cv = canvas();
    const DrawList planted = withPlantedText(cv.lists[0]);
    if (!oracle(planted, canvasTextContrast(planted)).empty()) return fail("the real measurement fails the oracle");
    const std::string caught = oracle(planted, passedState(planted));
    if (caught.empty()) return fail("planted: the passed state (no canvas measurement) was not caught");
    std::printf("a11y_gate_ext_check: OK planted ac01 (passed state caught: %s)\n", caught.c_str());
    return 0;
}

int rules() {
    using namespace mg::shell;
    if (readingOrderUpMoves({{0, 0}, {0, 40}, {0, 80}}) != 1) return fail("a top-down cycle has one upward move (the wrap)");
    if (readingOrderUpMoves({{0, 0}, {0, 80}, {0, 40}, {0, 120}}) != 2) return fail("a zig-zag cycle has two upward moves");
    if (readingOrderUpMoves({{0, 30}, {200, 10}, {0, 60}}) != 1) return fail("moves within the tolerance are not upward");
    if (readingOrderUpMoves({{0, 0}}) != 0) return fail("one stop has no order");
    std::vector<UiaElement> clean{{"w", "window", "Studio", "", true, 0, 0, 800, 600, -1, false},
                                  {"w/b", "button", "Play", "Starts playback", true, 10, 10, 80, 24, 0, false},
                                  {"w/s", "scroll area", "Tracks", "", true, 0, 100, 400, 200, 0, true},
                                  {"w/s/row", "row", "Bass", "", true, 0, 90, 400, 600, 2, false},
                                  {"w/h", "label", "", "", false, 0, 0, 0, 0, 0, false}};
    if (!uiaRuleFindings(clean).empty()) return fail("a clean tree reports a finding: " + uiaRuleFindings(clean)[0].rule);
    std::vector<UiaElement> bad = clean;
    bad.push_back({"w/zero", "button", "Zero", "", true, 5, 5, 0, 20, 0, false});
    bad.push_back({"w/out", "button", "Out", "", true, 790, 590, 40, 40, 0, false});
    bad.push_back({"w/ws", "button", "   ", "", true, 10, 40, 20, 20, 0, false});
    bad.push_back({"w/long", "label", std::string(600, 'a'), "", true, 10, 70, 20, 20, 0, false});
    bad.push_back({"w/help", "button", "Stop", "Stop", true, 100, 10, 80, 24, 0, false});
    const auto f = uiaRuleFindings(bad);
    const std::vector<std::pair<std::string, std::string>> want{{"uia.bounds_empty", "w/zero"},
                                                                {"uia.bounds_outside_parent", "w/out"},
                                                                {"uia.name_whitespace", "w/ws"},
                                                                {"uia.name_length", "w/long"},
                                                                {"uia.help_equals_name", "w/help"}};
    if (f.size() != want.size()) return fail("planted tree gives " + std::to_string(f.size()) + " findings, not 5");
    for (const auto& [rule, path] : want) {
        bool found = false;
        for (const A11yFinding& x : f) found = found || (x.rule == rule && x.path == path);
        if (!found) return fail("rule " + rule + " missed " + path);
    }
    std::printf("a11y_gate_ext_check: OK rules (reading order 4 cases; 5 of 5 tree rules reported, clean tree none)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(a11y_gate_ext_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac01-planted") return ac01Planted();
    if (mode == "rules") return rules();
    std::fprintf(stderr, "usage: a11y_gate_ext_check ac01|ac01-planted|rules\n");
    return 2;
}
