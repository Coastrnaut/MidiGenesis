// Qt-free semantic icon check (MG-403): links only mg_core; runs in every preset.
// Acceptance: contrast and colour redundancy tests; no copied DAW artwork.
// - every icon named in the design tokens is embedded and parses (16x16 grid, the supported subset only) into at least
//   one shape inside the grid; its meaning text is non-empty; the file names it as a MidiGenesis original (MG-312);
// - pairwise distinct shapes (coarse 32x32 masks differ in at least 6 cells), so no two meanings share a look;
// - every status word of the tokens (status.*) has an icon and a text label (colour is never the only cue);
// - every shell icon use names an existing icon;
// - refusals: wrong grid, unknown element, relative path command, colour other than currentColor, malformed text;
// - arcs: a half circle flattened from "A" ends exactly at its end point and stays on the radius.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/shell/icons.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

MG_TEST_MAIN(shell_icons_check) {
    const auto& icons = builtinIcons();
    CHECK(icons.size() == 16);
    std::set<std::string> ids;
    for (const auto& i : icons) {
        CHECK(ids.insert(i.id).second);
        CHECK(!i.meaning.empty());
        CHECK(!i.shapes.empty());
        const std::string_view raw = embeddedIconFile(i.file);
        CHECK(!raw.empty());
        CHECK(raw.find("MidiGenesis original icon, MG-312") != std::string_view::npos);
        for (const auto& s : i.shapes) {
            CHECK(s.points.size() >= 2);
            CHECK(s.filled || s.stroked);
            for (const auto& p : s.points) CHECK(p.x >= 0 && p.x <= 16 && p.y >= 0 && p.y <= 16);
        }
        CHECK(findIcon(i.id) == &i);
    }
    CHECK(findIcon("nope") == nullptr);
    CHECK(embeddedIconFile("nope.svg").empty());
    // distinct looks
    int pairs = 0;
    for (std::size_t a = 0; a < icons.size(); ++a)
        for (std::size_t b = a + 1; b < icons.size(); ++b) {
            const auto ma = iconMask(icons[a]), mb = iconMask(icons[b]);
            int diff = 0;
            for (std::size_t k = 0; k < ma.size(); ++k) diff += ma[k] != mb[k];
            if (diff < 6) std::fprintf(stderr, "too similar: %s / %s (%d cells)\n", icons[a].id.c_str(), icons[b].id.c_str(), diff);
            CHECK(diff >= 6);
            ++pairs;
        }
    CHECK(pairs == 120);
    // status words: icon + label (redundant cues)
    const auto tokens = Json::parse(roll::TrackPalette::embeddedTokens());
    CHECK(tokens.ok());
    const Json& status = tokens.value()["status"];
    CHECK(status.isObject() && status.size() == 10);
    for (const auto& [k, v] : status.asObject()) {
        CHECK(!v["label"].asString().empty());
        CHECK(findIcon(v["icon"].asString()) != nullptr);
        CHECK(!v["color"].asString().empty());
    }
    CHECK(shellIconUses().size() >= 3);
    for (const auto& u : shellIconUses()) CHECK(findIcon(u.icon) != nullptr);
    // save-state words of the project header (MG-397 ids)
    CHECK(saveStateIcon("saved") == "saved" && saveStateIcon("saved_to_file") == "saved");
    CHECK(saveStateIcon("saving") == "saving" && saveStateIcon("not_saved") == "not-saved");
    CHECK(saveStateIcon("save_failed") == "save-failed" && saveStateIcon("read_only") == "lock");
    CHECK(saveStateIcon("no_changes").empty() && saveStateIcon("bogus").empty());
    // refusals
    const char* bad[] = {
        "",
        "<svg viewBox=\"0 0 24 24\"><path d=\"M1 1 L2 2\" stroke=\"currentColor\"/></svg>",
        "<svg viewBox=\"0 0 16 16\"><image href=\"x.png\"/></svg>",
        "<svg viewBox=\"0 0 16 16\"><path d=\"m1 1 l2 2\" stroke=\"currentColor\"/></svg>",
        "<svg viewBox=\"0 0 16 16\"><path d=\"M1 1 C2 2 3 3 4 4\" stroke=\"currentColor\"/></svg>",
        "<svg viewBox=\"0 0 16 16\"><path d=\"M1 1 L2 2\" stroke=\"#FF0000\"/></svg>",
        "<svg viewBox=\"0 0 16 16\"><rect x=\"1\" y=\"1\" width=\"-2\" height=\"3\"/></svg>",
        "<svg viewBox=\"0 0 16 16\"><title>only a title</title></svg>",
        "<svg viewBox=\"0 0 16 16\"><path d=\"M1 1 L2\" stroke=\"currentColor\"/></svg>",
        "<svg viewBox=\"0 0 16 16\"><path d=\"M1 1 L2 2\" stroke=\"currentColor\" onload=\"x\"/></svg>",
    };
    for (const char* b : bad) CHECK(!parseIconSvg(b).ok());
    // arc flattening: half circle radius 4 centred (8,8) from (4,8) to (12,8)
    const auto arc = parseIconSvg("<svg viewBox=\"0 0 16 16\"><path d=\"M4 8 A4 4 0 0 1 12 8\" fill=\"none\" stroke=\"currentColor\"/></svg>");
    CHECK(arc.ok() && arc->size() == 1);
    const auto& pts = arc->front().points;
    CHECK(pts.size() >= 5);
    CHECK(pts.back() == (IconPoint{12, 8}));
    for (const auto& p : pts) CHECK(std::abs(std::hypot(p.x - 8, p.y - 8) - 4) < 1e-6);
    for (const auto& p : pts) CHECK(p.y <= 8 + 1e-9);  // sweep 1 from left to right goes over the top (y down)
    std::printf("shell_icons_check: OK (%zu icons, %d distinct pairs)\n", icons.size(), pairs);
    return 0;
}
