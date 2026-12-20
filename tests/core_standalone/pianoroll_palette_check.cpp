// Qt-free track palette check (MG-410): links only mg_core and runs in every preset incl. core-only.
// The embedded palette is the MG-312 token file; contrast and colour-vision separation meet the thresholds and match
// reference values computed by the MG-312 reference checker (formerly scripts/design_tokens.py); the stable-ID rule holds for IDs 0..10000; every note state
// combination has a distinct non-colour cue; label ink reaches 4.5:1; custom colours are accepted or rejected per theme;
// broken token documents are refused; the draw list carries patterns, dashed locked outlines and labels.
// `--dump` prints the computed values as JSON for `mg_repo_check design-tokens oracle` (independent comparison, MG-845).
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/pianoroll/palette.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

namespace {

const Theme kThemes[] = {Theme::Light, Theme::Dark, Theme::HighContrast};
const Cvd kViews[] = {Cvd::Normal, Cvd::Protan, Cvd::Deutan, Cvd::Tritan};
const char* kViewNames[] = {"normal", "protan", "deutan", "tritan"};

std::string readFile(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

bool near(double a, double b) { return std::fabs(a - b) <= 1e-9; }

Rgba hex(const char* s) { return parseHexColor(s).value(); }

int checkTokens() {
    const std::string onDisk = readFile(MG_TOKENS_FILE);
    CHECK(!onDisk.empty());
    CHECK(std::string(TrackPalette::embeddedTokens()) == onDisk);  // the build embedded the current token file
    auto j = Json::parse(onDisk);
    CHECK(j.ok());
    auto fromDisk = TrackPalette::fromTokens(j.value());
    CHECK(fromDisk.ok());
    const TrackPalette& p = TrackPalette::builtin();
    const auto& tp = j.value()["trackPalette"];
    for (int i = 0; i < 12; ++i) {
        CHECK(toHex(p.colors(Theme::Light)[std::size_t(i)]) == toHex(hex(tp["light"].asArray()[std::size_t(i)].asString().c_str())));
        CHECK(toHex(p.colors(Theme::Dark)[std::size_t(i)]) == toHex(hex(tp["dark"].asArray()[std::size_t(i)].asString().c_str())));
        CHECK(p.colors(Theme::HighContrast)[std::size_t(i)] == p.colors(Theme::Dark)[std::size_t(i)]);  // "highContrast": "dark"
        CHECK(fromDisk.value().colors(Theme::Light)[std::size_t(i)] == p.colors(Theme::Light)[std::size_t(i)]);
    }
    CHECK(p.patterns().size() == 4 && p.patterns()[0] == FillPattern::Solid && p.patterns()[3] == FillPattern::CrossHatch);
    CHECK(toHex(p.themeColor(Theme::Light, "canvas")) == j.value()["themes"]["light"]["colors"]["canvas"].asString());
    CHECK(toHex(p.themeColor(Theme::HighContrast, "canvasAlt")) == j.value()["themes"]["high-contrast"]["colors"]["canvasAlt"].asString());
    // Broken token documents are refused.
    auto broken = [&](auto mutate) {
        Json t = Json::parse(onDisk).value();
        mutate(t);
        auto r = TrackPalette::fromTokens(t);
        return !r.ok() && r.error().code == "pianoroll.tokens_malformed";
    };
    CHECK(broken([](Json& t) { t.mutObject().erase("trackPalette"); }));
    CHECK(broken([](Json& t) { t["trackPalette"]["light"].mutArray().pop_back(); }));
    CHECK(broken([](Json& t) { t["trackPalette"]["dark"].mutArray()[3] = Json("#12345G"); }));
    CHECK(broken([](Json& t) { t["trackPalette"]["patterns"].mutArray().pop_back(); }));
    CHECK(broken([](Json& t) { t["trackPalette"]["patterns"].mutArray()[1] = Json("stripes"); }));
    CHECK(broken([](Json& t) { t["themes"]["dark"]["colors"].mutObject().erase("canvas"); }));
    CHECK(broken([](Json& t) { t["trackPalette"]["highContrast"] = Json("neon"); }));
    CHECK(broken([](Json& t) { t = Json("not tokens"); }));
    std::puts("tokens: OK (embedded bytes equal resources/design/tokens.json; 8 broken documents refused)");
    return 0;
}

int checkMaths() {
    // Reference values computed with the MG-312 reference checker (then scripts/design_tokens.py), not with this code.
    CHECK(near(contrastRatio(hex("#0055BB"), hex("#FFFFFF")), 6.9606235630925815));
    CHECK(near(contrastRatio(hex("#777777"), hex("#FFFFFF")), 4.478089453577214));
    CHECK(near(contrastRatio(hex("#000000"), hex("#FFFFFF")), 21.0));
    const auto lab = labView(hex("#0055BB"), Cvd::Protan);
    CHECK(near(lab[0], 41.80995354274706) && near(lab[1], 12.814867052601153) && near(lab[2], -55.35808541989151));
    const auto lab2 = labView(hex("#EE5511"), Cvd::Tritan);
    CHECK(near(lab2[0], 55.14112563671631) && near(lab2[1], 77.59048173120509) && near(lab2[2], 36.63112677577631));
    const TrackPalette& p = TrackPalette::builtin();
    for (Theme t : kThemes) {
        const PaletteReport r = paletteReport(p, t);
        CHECK(r.minContrast >= kPaletteMinContrast);
        for (double d : r.minDeltaE) CHECK(d >= kPaletteMinDeltaE);
        std::printf("palette %s: min contrast %.3f, min dE normal %.2f protan %.2f deutan %.2f tritan %.2f\n",
                    std::string(themeName(t)).c_str(), r.minContrast, r.minDeltaE[0], r.minDeltaE[1], r.minDeltaE[2], r.minDeltaE[3]);
    }
    // Worst pairs reported by the reference checker: light tritan (3, 11) dE 16.231..., dark deutan (8, 11) dE 17.936...
    const PaletteReport lr = paletteReport(p, Theme::Light), dr = paletteReport(p, Theme::Dark);
    CHECK(near(lr.minDeltaE[3], 16.231188832670796) && lr.worstPair[3][0] == 3 && lr.worstPair[3][1] == 11);
    CHECK(near(dr.minDeltaE[2], 17.936903018519036) && dr.worstPair[2][0] == 8 && dr.worstPair[2][1] == 11);
    std::puts("maths: OK (contrast, Lab views and worst pairs equal the reference checker within 1e-9)");
    return 0;
}

int checkStyles() {
    const TrackPalette& p = TrackPalette::builtin();
    for (Theme t : kThemes)
        for (StableId id = 0; id <= 10'000; ++id) {
            const TrackStyle s = trackStyle(p, id, t);
            CHECK(s.color == p.colors(t)[id % 12]);
            CHECK(s.pattern == p.patterns()[(id / 12) % 4]);
            CHECK(s.label == std::to_string(id) && !s.custom && !s.customRejected);
        }
    // Very large IDs: no overflow; tracks sharing a colour differ by pattern or label.
    const StableId big = ~StableId(0);
    CHECK(trackStyle(p, big, Theme::Dark).color == p.colors(Theme::Dark)[big % 12]);
    for (StableId a = 0; a < 200; ++a)
        for (StableId b = a + 1; b < 200; ++b) {
            const TrackStyle sa = trackStyle(p, a, Theme::Light), sb = trackStyle(p, b, Theme::Light);
            if (sa.color == sb.color) CHECK(sa.pattern != sb.pattern || sa.label != sb.label);
        }
    std::puts("styles: OK (IDs 0..10000 x 3 themes follow the token rule; same-colour tracks differ by pattern or label)");
    return 0;
}

int checkCues() {
    std::vector<std::uint32_t> combos;
    for (std::uint32_t s = 0; s < 32; ++s)
        if (!((s & kProposedAdd) && (s & kProposedRemove))) combos.push_back(s);
    CHECK(combos.size() == 24);
    std::set<std::tuple<int, int, std::string>> sigs;
    for (std::uint32_t s : combos) {
        const NoteCues c = cuesFor(s, "7");
        sigs.insert({int(c.outline), c.overlay ? int(*c.overlay) : -1, c.text});
        if (s & kSelected) CHECK(c.outline == Outline::Thick);
        else if (s & (kLocked | kProposedAdd | kProposedRemove)) CHECK(c.outline == Outline::Dashed);
        else if (s & kContext) CHECK(c.outline == Outline::Thin);
        else CHECK(c.outline == Outline::None);
    }
    CHECK(sigs.size() == combos.size());  // every combination distinguishable without colour
    CHECK(cuesFor(0, "7").text == "7");
    CHECK(cuesFor(kContext, "7").text == "(7)");
    CHECK(cuesFor(kLocked | kContext, "7").text == "L (7)");
    CHECK(cuesFor(kProposedRemove, "7").overlay == FillPattern::CrossHatch);
    CHECK(cuesFor(kLocked | kProposedAdd, "12").text == "L+ 12");
    // Label ink over every palette colour, theme, active fill and context blend over both canvases.
    const TrackPalette& p = TrackPalette::builtin();
    double worst = 100.0;
    for (Theme t : kThemes) {
        const RenderTheme th = makeRenderTheme(p, t);
        for (Rgba c : p.colors(t)) {
            Rgba ghost = c;
            ghost.a = th.ghostAlpha;
            for (Rgba fill : {c, blendOver(ghost, p.themeColor(t, "canvas")), blendOver(ghost, p.themeColor(t, "canvasAlt"))})
                worst = std::min(worst, contrastRatio(labelInk(fill), fill));
        }
    }
    CHECK(worst >= kLabelMinContrast);
    CHECK(blend(Rgba{255, 0, 0, 255}, Rgba{0, 0, 255, 255}) == (Rgba{255, 0, 0, 255}));
    CHECK(blend(Rgba{255, 255, 255, 0}, Rgba{10, 20, 30, 255}) == (Rgba{10, 20, 30, 255}));
    CHECK(blend(Rgba{255, 255, 255, 128}, Rgba{0, 0, 0, 255}) == (Rgba{128, 128, 128, 255}));
    std::printf("cues: OK (24 state combinations distinct without colour; label ink min contrast %.3f)\n", worst);
    return 0;
}

int checkCustom() {
    const TrackPalette& p = TrackPalette::builtin();
    TrackLayer layer;
    layer.trackId = 5;
    layer.color = "#0055BB";  // readable on the light canvas, not on the dark one
    double ratio = 0;
    CHECK(checkCustomColor(p, hex("#0055BB"), Theme::Light, &ratio).ok() && ratio >= 3.0);
    const Status st = checkCustomColor(p, hex("#0055BB"), Theme::Dark, &ratio);
    CHECK(!st.ok() && st.error().code == "pianoroll.color_low_contrast" && ratio < 3.0);
    const TrackStyle light = trackStyle(p, 5, Theme::Light, &layer);
    CHECK(light.custom && !light.customRejected && light.color == hex("#0055BB"));
    const TrackStyle dark = trackStyle(p, 5, Theme::Dark, &layer);
    CHECK(!dark.custom && dark.customRejected && dark.color == p.colors(Theme::Dark)[5] && dark.customRatio < 3.0);
    const TrackStyle plain = trackStyle(p, 5, Theme::Light);
    CHECK(light.pattern == plain.pattern && light.label == plain.label);  // cues unaffected by customisation
    // A custom duplicate of another track's colour keeps a different label.
    TrackLayer dup;
    dup.trackId = 9;
    dup.color = toHex(p.colors(Theme::Light)[3]);
    CHECK(trackStyle(p, 9, Theme::Light, &dup).color == trackStyle(p, 3, Theme::Light).color);
    CHECK(trackStyle(p, 9, Theme::Light, &dup).label != trackStyle(p, 3, Theme::Light).label);
    // Malformed override (should not happen through MG-409) is ignored, not crashed on.
    TrackLayer bad;
    bad.trackId = 2;
    bad.color = "blue";
    CHECK(trackStyle(p, 2, Theme::Light, &bad).color == p.colors(Theme::Light)[2]);
    std::puts("custom: OK (accepted in light, rejected with ratio in dark, cues unchanged)");
    return 0;
}

int checkDrawList() {
    Composition c;
    for (int i = 0; i < 14; ++i) {
        Track t;
        t.id = c.allocateId();
        Note n;
        n.id = c.allocateId();
        n.start = 0;
        n.duration = 1920;
        n.pitch = 40 + i * 3;
        n.locked = (i == 1);
        t.notes.push_back(n);
        c.tracks.push_back(t);
    }
    auto scene = Scene::build(c).value();
    auto layers = TrackLayerModel::fromSong(c).value();
    CHECK(layers.setColor(c.tracks[2].id, std::string("#0055BB")).ok());
    Viewport vp;
    vp.width = 800;
    vp.height = 1000;
    vp.scrollY = (127 - 82) * 8 - 10;
    const TrackPalette& p = TrackPalette::builtin();
    const RenderTheme th = makeRenderTheme(p, Theme::Light, &layers);
    CHECK(th.background == p.themeColor(Theme::Light, "canvas") && th.rowAlt == p.themeColor(Theme::Light, "canvasAlt"));
    const DrawList dl = buildDrawList(scene, layers.renderOrder(), vp, th);
    std::set<std::string> texts;
    bool lockedDashed = false, customUsed = false, patterned = false;
    for (const auto& b : dl.batches) {
        const DrawStyle& s = dl.styles[b.style];
        for (const auto& t : b.texts) {
            CHECK(b.layer == DrawLayer::Label);
            texts.insert(t.text);
        }
        for (const auto& r : b.rects) {
            if (r.noteId == c.tracks[1].notes[0].id) lockedDashed = s.outline == Outline::Dashed;
            if (r.noteId == c.tracks[2].notes[0].id) customUsed = s.stroke == hex("#0055BB");
            if (r.noteId && s.pattern != FillPattern::Solid) patterned = true;
        }
    }
    const std::string a0 = std::to_string(c.tracks[0].id), l1 = std::to_string(c.tracks[1].id);
    CHECK(texts.count(a0) == 1);                 // active track label
    CHECK(texts.count("L (" + l1 + ")") == 1);   // locked context track
    CHECK(lockedDashed && customUsed && patterned);
    std::printf("drawlist: OK (%zu labels, dashed locked outline, custom colour, track patterns)\n", texts.size());
    return 0;
}

int dump() {
    const TrackPalette& p = TrackPalette::builtin();
    std::printf("{\"themes\": {");
    bool firstTheme = true;
    for (Theme t : kThemes) {
        std::printf("%s\"%s\": {\"colors\": [", firstTheme ? "" : ", ", std::string(themeName(t)).c_str());
        firstTheme = false;
        const auto& cols = p.colors(t);
        for (std::size_t i = 0; i < cols.size(); ++i) std::printf("%s\"%s\"", i ? ", " : "", toHex(cols[i]).c_str());
        std::printf("], \"canvas\": [\"%s\", \"%s\"], \"contrast\": [", toHex(p.themeColor(t, "canvas")).c_str(),
                    toHex(p.themeColor(t, "canvasAlt")).c_str());
        for (std::size_t i = 0; i < cols.size(); ++i)
            std::printf("%s[%.17g, %.17g]", i ? ", " : "", contrastRatio(cols[i], p.themeColor(t, "canvas")),
                        contrastRatio(cols[i], p.themeColor(t, "canvasAlt")));
        std::printf("], \"lab\": {");
        for (int v = 0; v < 4; ++v) {
            std::printf("%s\"%s\": [", v ? ", " : "", kViewNames[v]);
            for (std::size_t i = 0; i < cols.size(); ++i) {
                const auto l = labView(cols[i], kViews[v]);
                std::printf("%s[%.17g, %.17g, %.17g]", i ? ", " : "", l[0], l[1], l[2]);
            }
            std::printf("]");
        }
        const PaletteReport r = paletteReport(p, t);
        std::printf("}, \"minDeltaE\": {");
        for (int v = 0; v < 4; ++v)
            std::printf("%s\"%s\": [%.17g, %d, %d]", v ? ", " : "", kViewNames[v], r.minDeltaE[std::size_t(v)],
                        r.worstPair[std::size_t(v)][0], r.worstPair[std::size_t(v)][1]);
        std::printf("}, \"styles\": [");
        for (StableId id = 0; id <= 10'000; ++id) {
            const TrackStyle s = trackStyle(p, id, t);
            static const char* names[] = {"solid", "diagonal", "dots", "cross-hatch"};
            std::printf("%s[\"%s\", \"%s\", \"%s\"]", id ? ", " : "", toHex(s.color).c_str(), names[int(s.pattern)], s.label.c_str());
        }
        std::printf("]}");
    }
    std::printf("}}\n");
    return 0;
}

// MG-1558: the system high-contrast pairs replace canvas, text, grid and selection; notes keep their palette styling.
int checkSystemContrast() {
    const TrackPalette& p = TrackPalette::builtin();
    const RenderTheme base = makeRenderTheme(p, Theme::HighContrast);
    const SystemContrastPairs pairs{{0, 0, 32, 0}, {255, 255, 0, 10}, {0, 255, 255, 128}, {0, 0, 0, 255}};
    const RenderTheme th = withSystemContrast(base, pairs);
    const Rgba win{0, 0, 32, 255}, txt{255, 255, 0, 255}, hil{0, 255, 255, 255};
    CHECK(th.background == win && th.rowAlt == win);
    CHECK(th.text == txt && th.gridBar == txt && th.gridBeat == txt);
    CHECK(th.selection == hil);
    CHECK(th.ghostAlpha == base.ghostAlpha && th.dimGhosts == base.dimGhosts);
    for (StableId id : {StableId(1), StableId(7), StableId(30)}) CHECK(th.trackColor(id) == base.trackColor(id));
    NoteItem n;
    n.trackId = 3;
    n.locked = true;
    const DrawStyle s0{{1, 2, 3, 255}, {4, 5, 6, 255}, FillPattern::Solid, Outline::None};
    const DrawStyle a = th.noteStyle(n, true, s0), b = base.noteStyle(n, true, s0);
    CHECK(a.pattern == b.pattern && a.outline == b.outline);
    CHECK(th.noteLabel(n, false) == base.noteLabel(n, false));
    CHECK(th.labelInk(Rgba{250, 250, 250, 255}) == base.labelInk(Rgba{250, 250, 250, 255}));
    // The same pairs give the same theme (deterministic); token themes are untouched by the function.
    CHECK(withSystemContrast(base, pairs).background == th.background);
    CHECK(makeRenderTheme(p, Theme::HighContrast).background == base.background);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_palette_check, int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--dump") return dump();
    if (checkTokens() || checkMaths() || checkStyles() || checkCues() || checkCustom() || checkDrawList() || checkSystemContrast()) return 1;
    std::puts("pianoroll_palette_check: OK");
    return 0;
}
