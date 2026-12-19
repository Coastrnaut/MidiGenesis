// MG-3743 Qt-free check: the industrial_metal and metal presets (general genre traits only) are selected by prompt
// words, compose for seeds 1..8 with a distorted guitar, carry derived:rock weights without shadowing the MG-3636
// `industrial` analysis profile; a prompt that names a genre word without a preset gets an honest, failed genre item
// with a reason and suggestions, and the fallback announcement says "did you mean".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/preset_alias.h"
#include "midigenesis/generators/song.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

void expectPreset(const std::string& prompt, const std::string& preset) {
    const auto r = gen::resolvePromptPreset(prompt);
    check(!r.fallback && r.preset == preset, "'" + prompt + "' -> " + preset + " (got " + r.preset + ")");
    check(r.announcement.find(r.matchedPhrase) != std::string::npos, "'" + prompt + "' announcement names the matched phrase");
    check(r.unmatchedGenre.empty() && r.suggestions.empty(), "'" + prompt + "' has no unmatched genre word");
}

const analysis::AdherenceItem* genreItem(const analysis::AdherenceReport& r) {
    for (const auto& i : r.items)
        if (i.constraint == "genre") return &i;
    return nullptr;
}

// A small piece at `bpm` composed with the fallback preset, as generate --prompt would on a fallback.
Composition pieceAt(double bpm, const std::string& preset) {
    gen::ComposeRequest req;
    req.preset = preset;
    req.tempo = bpm;
    req.totalBars = 8;
    req.seed = 1;
    auto c = gen::composeSong(req);
    check(c.ok(), "compose " + preset);
    return c.ok() ? c.value() : Composition{};
}
}  // namespace

MG_TEST_MAIN(genre_preset_industrial_check) {
    // ---- US1 / SC-001: the 11 planted prompts ----
    expectPreset("dark industrial metal at 140 bpm in E minor", "industrial_metal");
    for (const char* p : {"industrial", "industrial rock", "industrial metal"}) expectPreset(p, "industrial_metal");
    for (const char* p : {"metal", "heavy metal", "thrash metal", "thrash", "doom metal", "death metal", "nu metal"}) expectPreset(p, "metal");

    // ---- catalogue: appended after the earlier 57, earlier order unchanged ----
    const auto& all = gen::genreProfiles();
    check(all.size() == 59, "59 profiles");
    if (all.size() == 59) {
        check(all[57].preset.id == "industrial_metal" && all[58].preset.id == "metal", "new presets appended last");
        check(all[56].preset.id == "trap", "trap stays the 57th profile");
        check(all[57].family == "electronic" && all[58].family == "popular", "families");
        check(all[57].sources == "general practice convention" && all[58].sources == "general practice convention", "no cited source claimed");
    }

    // ---- US1 scenario 4 / SC-004: seeds 1..8 compose; guitar is the distortion guitar ----
    for (const std::string id : {"industrial_metal", "metal"}) {
        auto prof = gen::findGenreProfile(id);
        check(prof.ok(), id + " is catalogued");
        if (!prof.ok()) continue;
        for (std::uint64_t seed = 1; seed <= 8; ++seed) {
            gen::ComposeRequest req;
            req.preset = id;
            req.seed = seed;
            auto c = gen::composeSong(req);
            check(c.ok(), id + " seed " + std::to_string(seed) + " composes");
            if (!c.ok()) continue;
            for (const auto& spec : prof.value().preset.roles) {
                const bool has = std::any_of(c.value().tracks.begin(), c.value().tracks.end(), [&](const Track& t) { return t.role == spec.role; });
                check(has, id + " seed " + std::to_string(seed) + " has a track for every preset role");
            }
            const bool distorted = std::any_of(c.value().tracks.begin(), c.value().tracks.end(),
                                               [](const Track& t) { return t.role == TrackRole::Guitar && t.program == 30; });
            check(distorted, id + " seed " + std::to_string(seed) + " guitar uses GM program 30 (distortion guitar)");
        }
    }

    // ---- FR-004: weights derived from rock; the MG-3636 industrial profile is not shadowed ----
    for (const std::string id : {"industrial_metal", "metal"}) {
        auto w = analysis::weightProfileFor(id);
        check(w.ok() && w.value().basis == "derived:rock", id + " weights derived:rock");
    }
    {
        auto w = analysis::weightProfileFor("industrial");
        check(w.ok() && w.value().name == "industrial" && w.value().basis != "derived:rock", "'industrial' analysis profile still its own");
    }

    // ---- US2 / SC-002: unmatched genre word -> failed soft genre item with a reason ----
    {
        const auto q = ai::compilePrompt("punk at 150 bpm");
        check(!q.genre && q.presetResolution.fallback && q.presetResolution.unmatchedGenre == "punk", "punk is an unmatched genre word");
        const auto rep = analysis::promptAdherence(q, pieceAt(150, q.presetResolution.preset));
        const auto* g = genreItem(rep);
        check(g && !g->satisfied && !g->hard, "punk: soft failed genre item");
        if (g) {
            check(g->requested == "punk (no preset)" && g->actual == "progressive_trance (default)", "punk: requested/actual text");
            check(g->reason == "no preset matches \"punk\"; the default preset progressive_trance was used; did you mean rock?", "punk: reason (got " + g->reason + ")");
        }
        check(rep.score < 1.0, "punk: score below 1.0");
    }
    {
        const auto q = ai::compilePrompt("electronic music at 120 bpm");
        const auto rep = analysis::promptAdherence(q, pieceAt(120, q.presetResolution.preset));
        const auto* g = genreItem(rep);
        check(g && g->reason.find("did you mean techno, house or synthwave?") != std::string::npos, "electronic: three suggestions");
    }
    {
        const auto q = ai::compilePrompt("a song about the sea at 90 bpm");
        check(q.presetResolution.fallback && q.presetResolution.unmatchedGenre.empty(), "no genre word: nothing unmatched");
        const auto rep = analysis::promptAdherence(q, pieceAt(90, q.presetResolution.preset));
        check(genreItem(rep) == nullptr && rep.score == 1.0, "no genre word: no genre item, score unchanged");
    }
    {
        const auto q = ai::compilePrompt("a funk song at 104 bpm");
        const auto rep = analysis::promptAdherence(q, pieceAt(104, "funk"));
        const auto* g = genreItem(rep);
        check(g && g->requested == "funk" && g->reason.empty(), "matched genre: item as before, no reason");
    }

    // ---- US3: fallback announcement says "did you mean"; the listed words are no aliases and suggest catalogued presets ----
    {
        const auto r = gen::resolvePromptPreset("punk at 150 bpm");
        check(r.announcement == "no genre word in the prompt matched a preset; using the default preset progressive_trance (see: midigenesis aliases); "
                                "\"punk\" names no preset (did you mean rock?)", "punk announcement (got " + r.announcement + ")");
        const auto two = gen::resolvePromptPreset("grunge and reggae");
        check(two.unmatchedGenre == "grunge" && two.otherUnmatched == std::vector<std::string>{"reggae"}, "first word reported, later ones kept");
        const auto none = gen::resolvePromptPreset("a song about the sea");
        check(none.announcement == "no genre word in the prompt matched a preset; using the default preset progressive_trance (see: midigenesis aliases)",
              "no genre word: announcement unchanged");
        std::set<std::string> ids;
        for (const auto& g : all) ids.insert(g.preset.id);
        for (const char* w : {"punk", "grunge", "emo", "shoegaze", "ska", "hardcore", "grindcore", "ebm", "goth", "disco", "gospel", "afrobeat",
                              "salsa", "reggae", "dub", "electronic", "edm", "folk", "latin", "chill", "prog", "rap"}) {
            const auto x = gen::resolvePromptPreset(w);
            check(x.fallback && x.unmatchedGenre == w, std::string(w) + " is listed and no alias");
            check(!x.suggestions.empty(), std::string(w) + " has a suggestion");
            for (const auto& s : x.suggestions) check(ids.count(s) == 1, std::string(w) + " suggests catalogued preset " + s);
        }
    }

    if (failures) {
        std::printf("genre_preset_industrial_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("genre_preset_industrial_check: OK\n");
    return 0;
}
